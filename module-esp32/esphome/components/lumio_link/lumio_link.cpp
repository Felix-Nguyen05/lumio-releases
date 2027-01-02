#include "lumio_link.h"
#include "esphome/core/application.h"
#include "esphome/core/log.h"
#include "esphome/core/preferences.h"
#include "esphome/core/version.h"
#include <cinttypes>
#include <cstring>
#ifdef USE_ESP32
#include <esp_app_desc.h>
#include <esp_ota_ops.h>
#endif

namespace esphome::lumio_link {

ESPHOME_LOG_TAG(TAG, "lumio_link");

static constexpr uint8_t FIRMWARE[3] = {0, 2, 1};
// Channel 7
static constexpr uint8_t LIST = 0x01, SET = 0x02, THING = 0x81, STATE = 0x82;
static constexpr uint8_t NONE = 0, BOOL = 1, NUMBER = 2, STRING = 3, LEVEL = 4;
// Channel 6
static constexpr uint8_t ASK = 1, BEGIN = 2, DATA = 3, END = 4, KEEP = 5, ABORT = 6, INFO = 0x81;
// Channel 8, with ASK and INFO of the same numbers
static constexpr uint8_t SET_PLAN = 2;
static constexpr uint32_t PLAN_KEY = 0x4C504C31;  // in the flash, over every firmware

static constexpr size_t NAME_LIMIT = 64, TEXT_LIMIT = 200;
static constexpr uint32_t TRIAL = 180000, DATA_WAIT = 60000, REST = 1000;

#if defined(CONFIG_IDF_TARGET_ESP32)
static constexpr uint8_t HARDWARE = 1;
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
static constexpr uint8_t HARDWARE = 2;
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
static constexpr uint8_t HARDWARE = 3;
#elif defined(CONFIG_IDF_TARGET_ESP32C6)
static constexpr uint8_t HARDWARE = 4;
#elif defined(USE_HOST)
static constexpr uint8_t HARDWARE = 0xFF;
#else
#error "lumio_link: ESP32, ESP32-C3, ESP32-C6 or ESP32-S3"
#endif

static void put32(uint8_t *out, uint32_t value) {
  for (int i = 0; i < 4; i++)
    out[i] = value >> (24 - 8 * i);
}
static uint32_t get32(const uint8_t *in) {
  return static_cast<uint32_t>(in[0]) << 24 | static_cast<uint32_t>(in[1]) << 16 | static_cast<uint32_t>(in[2]) << 8 | in[3];
}
/// Length first unless plain; never cuts a UTF-8 character in two.
static size_t put_text(uint8_t *out, const char *text, size_t length, size_t limit, bool plain = false) {
  if (length > limit) {
    length = limit;
    while (length > 0 && (text[length] & 0xC0) == 0x80)
      length--;
  }
  if (!plain)
    *out++ = length;
  memcpy(out, text, length);
  return length + (plain ? 0 : 1);
}

bool load_plan(Plan &plan) { return global_preferences->make_preference<Plan>(PLAN_KEY, true).load(&plan); }

LumioLink::LumioLink() : wire_(this, HARDWARE, FIRMWARE, 1 << CH_CONTROL | 1 << CH_FIRMWARE | 1 << CH_THINGS | 1 << CH_PLAN) {}

void LumioLink::setup() {
#if defined(USE_ESP32) && defined(USE_OTA_ROLLBACK)
  esp_ota_img_states_t state;
  this->trial_ = esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK &&
                 state == ESP_OTA_IMG_PENDING_VERIFY;
#endif
}

void LumioLink::dump_config() {
  ESP_LOGCONFIG(TAG, "Lumio Link: %u things%s", static_cast<unsigned>(this->things_.size()), this->trial_ ? ", on trial" : "");
}

void LumioLink::collect_() {
  this->collected_ = true;
  auto add = [this](EntityBase *entity, Kind kind) {
    // Without a name: safe mode, where nothing was set up.
    if (!entity->is_internal() && !entity->get_name().empty() && this->things_.size() < 255)
      this->things_.push_back({entity, kind, false});
  };
#ifdef USE_SENSOR
  for (auto *it : App.get_sensors())
    add(it, SENSOR);
#endif
#ifdef USE_BINARY_SENSOR
  for (auto *it : App.get_binary_sensors())
    add(it, BINARY);
#endif
#ifdef USE_SWITCH
  for (auto *it : App.get_switches())
    add(it, SWITCH);
#endif
#ifdef USE_LIGHT
  for (auto *it : App.get_lights())
    add(it, LIGHT);
#endif
#ifdef USE_BUTTON
  for (auto *it : App.get_buttons())
    add(it, BUTTON);
#endif
#ifdef USE_TEXT_SENSOR
  for (auto *it : App.get_text_sensors())
    add(it, TEXT);
#endif
}

void LumioLink::changed_(EntityBase *entity) {
  for (auto &thing : this->things_) {
    if (thing.entity == entity) {
      thing.dirty = true;
      return;
    }
  }
}

void LumioLink::greeted() {
  this->listing_ = this->ask_ = this->ask_plan_ = this->resting_ = false;
}

void LumioLink::sent(bool arrived) {
  if (arrived) {
    if (this->flying_ == FLYING_THING)
      this->list_++;
    return;
  }
  if (this->flying_ == FLYING_INFO) {
    this->ask_ = true;
  } else if (this->flying_ == FLYING_PLAN) {
    this->ask_plan_ = true;
  } else if (this->flying_ == FLYING_STATE) {
    this->things_[this->flying_state_].dirty = true;
  }
  this->resting_ = true;
  this->rest_from_ = millis();
}

void LumioLink::loop() {
  uint8_t byte;
  const uint32_t now = millis();
  while (this->available() && this->read_byte(&byte))
    this->wire_.feed(byte, now);
  this->wire_.tick(now);
  this->say_next_();
  if (this->backend_ && !this->leaving_ && millis() - this->data_at_ > DATA_WAIT)  // not now: data_at_ may be later
    this->stop_firmware_(0);
  if (this->trial_ && now > TRIAL) {
    ESP_LOGE(TAG, "The panel did not confirm this firmware; going back");
    App.reboot();  // still on trial, so the bootloader starts the one before it
  }
}

void LumioLink::say_next_() {
  if (!this->wire_.open() || this->wire_.busy() || this->leaving_)
    return;
  const uint32_t now = millis();
  if (this->resting_ && now - this->rest_from_ < REST)
    return;
  this->resting_ = false;
  uint8_t out[MAX_PAYLOAD];
  if (this->ask_) {
    this->ask_ = false;
    this->flying_ = FLYING_INFO;
    this->wire_.send(CH_FIRMWARE, out, this->info_(out), now);
    return;
  }
  if (this->ask_plan_) {
    this->ask_plan_ = false;
    this->flying_ = FLYING_PLAN;
    this->wire_.send(CH_PLAN, out, this->plan_info_(out), now);
    return;
  }
  if (!this->listing_)
    return;
  if (this->list_ < this->things_.size()) {
    this->flying_ = FLYING_THING;
    this->wire_.send(CH_THINGS, out, this->thing_(this->list_, out), now);
    return;
  }
  if (this->backend_)
    return;  // the wire belongs to the firmware until it is through
  for (size_t i = 0; i < this->things_.size(); i++) {
    const uint8_t index = (this->next_state_ + i) % this->things_.size();
    if (!this->things_[index].dirty)
      continue;
    this->things_[index].dirty = false;
    this->next_state_ = index + 1;
    this->flying_ = FLYING_STATE;
    this->flying_state_ = index;
    this->wire_.send(CH_THINGS, out, this->state_(index, out), now);
    return;
  }
}

size_t LumioLink::thing_(uint8_t index, uint8_t *out) {
  const Thing &thing = this->things_[index];
  size_t n = 0;
  out[n++] = THING;
  out[n++] = index;
  out[n++] = this->things_.size();
  out[n++] = thing.kind;
  out[n++] = 0;
  put32(out + n, thing.entity->get_entity_key());
  n += 4;
  char name[ENTITY_NAME_BUF_SIZE];
  const size_t length = thing.entity->write_name_to(name, sizeof(name));
  n += put_text(out + n, name, length, NAME_LIMIT);
#ifdef USE_SENSOR
  if (thing.kind == SENSOR) {
    const auto unit = static_cast<sensor::Sensor *>(thing.entity)->get_unit_of_measurement_ref();
    return n + put_text(out + n, unit.c_str(), unit.size(), NAME_LIMIT);
  }
#endif
  out[n++] = 0;
  return n;
}

size_t LumioLink::state_(uint8_t index, uint8_t *out) {
  EntityBase *entity = this->things_[index].entity;
  out[0] = STATE;
  out[1] = index;
  out[2] = NONE;
  switch (this->things_[index].kind) {
#ifdef USE_SENSOR
    case SENSOR: {
      auto *it = static_cast<sensor::Sensor *>(entity);
      if (!it->has_state() || std::isnan(it->state))
        return 3;
      uint32_t raw;
      memcpy(&raw, &it->state, sizeof(raw));
      out[2] = NUMBER;
      put32(out + 3, raw);
      return 7;
    }
#endif
#ifdef USE_BINARY_SENSOR
    case BINARY: {
      auto *it = static_cast<binary_sensor::BinarySensor *>(entity);
      if (!it->has_state())
        return 3;
      out[2] = BOOL;
      out[3] = it->state;
      return 4;
    }
#endif
#ifdef USE_SWITCH
    case SWITCH:
      out[2] = BOOL;
      out[3] = static_cast<switch_::Switch *>(entity)->state;
      return 4;
#endif
#ifdef USE_LIGHT
    case LIGHT: {
      const auto &values = static_cast<light::LightState *>(entity)->remote_values;
      out[2] = LEVEL;
      out[3] = values.is_on();
      out[4] = static_cast<uint8_t>(values.get_brightness() * 255.0f + 0.5f);
      return 5;
    }
#endif
#ifdef USE_TEXT_SENSOR
    case TEXT: {
      auto *it = static_cast<text_sensor::TextSensor *>(entity);
      if (!it->has_state())
        return 3;
      out[2] = STRING;
      return 3 + put_text(out + 3, it->state.data(), it->state.size(), TEXT_LIMIT, true);
    }
#endif
    default:
      return 3;
  }
}

size_t LumioLink::info_(uint8_t *out) {
  out[0] = INFO;
  out[1] = this->trial_;
#ifdef USE_ESP32
  memcpy(out + 2, esp_app_get_description()->app_elf_sha256, 8);
#else
  put32(out + 2, App.get_config_hash());
  put32(out + 6, static_cast<uint32_t>(App.get_build_time()));
#endif
  const auto &name = App.get_name();
  return 10 + put_text(out + 10, name.c_str(), name.size(), NAME_LIMIT);
}

uint8_t LumioLink::take(uint8_t chan, const uint8_t *payload, size_t length) {
  if (length == 0)
    return UNKNOWN_COMMAND;
  if (chan == CH_FIRMWARE)
    return this->firmware_(payload, length);
  if (chan == CH_PLAN)
    return this->plan_(payload, length);
  if (chan != CH_THINGS)
    return UNKNOWN_COMMAND;
  if (payload[0] == LIST) {
    if (!this->collected_)
      this->collect_();
    this->list_ = 0;
    this->listing_ = true;
    if (this->flying_ == FLYING_THING || this->flying_ == FLYING_STATE)
      this->flying_ = FLYING_NOTHING;  // the answer to one of the list before does not count for this one
    for (auto &thing : this->things_)
      thing.dirty = thing.kind != BUTTON;
    return 0;
  }
  return payload[0] == SET ? this->set_(payload, length) : UNKNOWN_COMMAND;
}

uint8_t LumioLink::set_(const uint8_t *p, size_t length) {
  if (length < 3)
    return WRONG_VALUE;
  if (p[1] >= this->things_.size())
    return NO_SUCH_THING;
  const Thing &thing = this->things_[p[1]];
  const uint8_t type = p[2];
  switch (thing.kind) {
#ifdef USE_SWITCH
    case SWITCH:
      if (type != BOOL || length != 4)
        return WRONG_VALUE;
      static_cast<switch_::Switch *>(thing.entity)->control(p[3] != 0);
      return 0;
#endif
#ifdef USE_LIGHT
    case LIGHT: {
      if (!(type == BOOL && length == 4) && !(type == LEVEL && length == 5))
        return WRONG_VALUE;
      auto call = static_cast<light::LightState *>(thing.entity)->make_call();
      call.set_state(p[3] != 0);
      if (type == LEVEL && p[3] != 0)
        call.set_brightness(p[4] / 255.0f);
      call.perform();
      return 0;
    }
#endif
#ifdef USE_BUTTON
    case BUTTON:
      if (type != NONE)
        return WRONG_VALUE;
      static_cast<button::Button *>(thing.entity)->press();
      return 0;
#endif
    default:
      return WRONG_VALUE;  // a sensor cannot be told what it measures
  }
}

uint8_t LumioLink::stop_firmware_(uint8_t error) {
  if (this->backend_)
    this->backend_->abort();
  this->backend_.reset();
  this->fast_.stop();
  return error;
}

uint8_t LumioLink::firmware_(const uint8_t *p, size_t length) {
  this->data_at_ = millis();
  switch (p[0]) {
    case ASK:
      this->ask_ = true;
      return 0;
    case BEGIN: {
      if (length != 21)
        return WRONG_VALUE;
      this->stop_firmware_(0);
      this->size_ = get32(p + 1);
      this->written_ = 0;
      this->backend_ = ota::make_ota_backend();
      const auto result = this->backend_->begin(this->size_);
      if (result != ota::OTA_RESPONSE_OK) {
        this->backend_.reset();  // begin() has nothing open that abort() would close
        return result == ota::OTA_RESPONSE_ERROR_ESP32_NOT_ENOUGH_SPACE ? TOO_LARGE : WRITE_FAILED;
      }
      char md5[33];
      for (int i = 0; i < 16; i++)
        snprintf(md5 + 2 * i, 3, "%02x", p[5 + i]);
      this->backend_->set_update_md5(md5);
      this->fast_.start();
      ESP_LOGI(TAG, "New firmware, %" PRIu32 " bytes", this->size_);
      return 0;
    }
    case DATA: {
      if (!this->backend_)
        return NOT_BEGUN;
      if (length < 6 || get32(p + 1) != this->written_ || this->written_ + (length - 5) > this->size_)
        return this->stop_firmware_(WRONG_OFFSET);
      uint8_t data[MAX_PAYLOAD];
      memcpy(data, p + 5, length - 5);
      if (this->backend_->write(data, length - 5) != ota::OTA_RESPONSE_OK)
        return this->stop_firmware_(WRITE_FAILED);
      this->written_ += length - 5;
      return 0;
    }
    case END: {
      if (!this->backend_)
        return NOT_BEGUN;
      if (this->written_ != this->size_ || this->backend_->end() != ota::OTA_RESPONSE_OK)
        return this->stop_firmware_(NOT_AN_IMAGE);
      this->leave_();
      return 0;
    }
    case KEEP:
      this->keep_();
      return 0;
    case ABORT:
      return this->stop_firmware_(0);
    default:
      return UNKNOWN_COMMAND;
  }
}

size_t LumioLink::plan_info_(uint8_t *out) {
  out[0] = INFO;
  out[1] = plan_desk.running ? 0 : 1;
  put32(out + 2, plan_desk.now.id);
  return 6;
}

uint8_t LumioLink::plan_(const uint8_t *p, size_t length) {
  if (p[0] == ASK) {
    if (!plan_desk.running)
      load_plan(plan_desk.now);  // nobody else has: these parts kept crashing, and the panel is to know which
    this->ask_plan_ = true;
    return 0;
  }
  if (p[0] != SET_PLAN)
    return UNKNOWN_COMMAND;
  Plan plan;
  if (!plan.read(p + 1, length - 1))
    return WRONG_VALUE;
  if (this->leaving_)
    return plan == plan_desk.now ? 0 : NOT_NOW;
  // A restart now would bring the old firmware back, or cut the new one off.
  if (this->trial_ || this->backend_)
    return NOT_NOW;
  const uint8_t error = plan_desk.rules == nullptr ? 0 : plan_desk.rules->check(plan);
  if (error != 0 || (plan_desk.running && plan == plan_desk.now))
    return error;
  if (!global_preferences->make_preference<Plan>(PLAN_KEY, true).save(&plan) || !global_preferences->sync())
    return WRITE_FAILED;
  ESP_LOGI(TAG, "New plan %08" PRIx32, plan.id);
  plan_desk.now = plan;
  if (this->safe_mode_ != nullptr)
    this->safe_mode_->mark_successful();  // the crashes before were of another plan
  this->leave_();
  return 0;
}

void LumioLink::leave_() {
  this->leaving_ = true;
  this->set_timeout(300, []() { App.safe_reboot(); });
}

void LumioLink::keep_() {
  if (this->safe_mode_ != nullptr)
    this->safe_mode_->mark_successful();
#if defined(USE_ESP32) && defined(USE_OTA_ROLLBACK)
  esp_ota_mark_app_valid_cancel_rollback();
#endif
  this->trial_ = false;
}

}  // namespace esphome::lumio_link
