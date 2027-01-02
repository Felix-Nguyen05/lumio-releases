#pragma once
#include "esphome/components/ota/ota_backend.h"
#include "esphome/components/ota/ota_backend_factory.h"
#include "esphome/components/safe_mode/safe_mode.h"
#include "esphome/components/uart/uart.h"
#include "esphome/core/component.h"
#include "esphome/core/controller_registry.h"
#include "esphome/core/entity_includes.h"
#include "esphome/core/helpers.h"
#include "lumio_plan.h"
#include "lumio_wire.h"
#include <vector>

namespace esphome::lumio_link {

/// Why a frame is turned down.
static constexpr uint8_t UNKNOWN_COMMAND = 1, NO_SUCH_THING = 2, WRONG_VALUE = 3, NOT_BEGUN = 4, TOO_LARGE = 5, WRONG_OFFSET = 6,
                         WRITE_FAILED = 7, NOT_AN_IMAGE = 8, BAD_PIN = 9, NOT_NOW = 10;

/// What was kept over the last restart. false: nothing.
bool load_plan(Plan &plan);

class LumioLink final : public ota::OTAComponent, public uart::UARTDevice, public Wire::Host {
 public:
  LumioLink();
  void setup() override;
  void loop() override;
  void dump_config() override;
  // Before the sensors, so that the wire answers while a slow one still starts.
  float get_setup_priority() const override { return setup_priority::BUS; }
  void set_safe_mode(safe_mode::SafeModeComponent *safe_mode) { this->safe_mode_ = safe_mode; }

  // Called by ControllerRegistry whenever something has a new state.
#define ENTITY_TYPE_(type, singular, plural, count, upper)
#define ENTITY_CONTROLLER_TYPE_(type, singular, plural, count, upper, callback) \
  void on_##callback(type *obj) { this->changed_(obj); }
#include "esphome/core/entity_types.h"
#undef ENTITY_TYPE_
#undef ENTITY_CONTROLLER_TYPE_

  // Wire::Host
  void write(const uint8_t *data, size_t length) override { this->write_array(data, length); }
  uint8_t take(uint8_t chan, const uint8_t *payload, size_t length) override;
  void greeted() override;
  void sent(bool arrived) override;

 protected:
  enum Kind : uint8_t { SENSOR = 1, BINARY = 2, SWITCH = 3, LIGHT = 4, BUTTON = 5, TEXT = 6 };
  enum Flying : uint8_t { FLYING_NOTHING, FLYING_INFO, FLYING_THING, FLYING_STATE, FLYING_PLAN };
  struct Thing {
    EntityBase *entity;
    Kind kind;
    bool dirty;
  };
  void collect_();
  void changed_(EntityBase *entity);
  void say_next_();
  size_t thing_(uint8_t index, uint8_t *out);
  size_t state_(uint8_t index, uint8_t *out);
  size_t info_(uint8_t *out);
  size_t plan_info_(uint8_t *out);
  uint8_t set_(const uint8_t *p, size_t length);
  uint8_t firmware_(const uint8_t *p, size_t length);
  uint8_t stop_firmware_(uint8_t error);
  uint8_t plan_(const uint8_t *p, size_t length);
  void leave_();
  void keep_();

  Wire wire_;
  std::vector<Thing> things_;
  safe_mode::SafeModeComponent *safe_mode_{nullptr};
  ota::OTABackendPtr backend_;
  HighFrequencyLoopRequester fast_;
  uint32_t size_{0}, written_{0}, data_at_{0};
  uint32_t rest_from_{0};       // after a state that nobody confirmed: no new one for a second
  uint8_t list_{0};             // the next thing to be named
  uint8_t next_state_{0};       // where the search for a dirty one goes on, so that a busy one does not hold up the others
  uint8_t flying_state_{0};     // whose state is on its way, while that is FLYING_STATE
  Flying flying_{FLYING_NOTHING};
  bool collected_{false}, listing_{false}, ask_{false}, ask_plan_{false}, resting_{false}, trial_{false}, leaving_{false};
};

}  // namespace esphome::lumio_link
