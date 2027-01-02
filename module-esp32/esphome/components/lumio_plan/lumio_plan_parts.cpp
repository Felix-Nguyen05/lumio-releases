#include "lumio_plan_parts.h"
#include "esphome/components/lumio_link/lumio_link.h"
#include "esphome/core/log.h"
#include <algorithm>
#include <cinttypes>

namespace esphome::lumio_plan {

ESPHOME_LOG_TAG(TAG, "lumio_plan");

using lumio_link::NO_PIN;
using lumio_link::Plan;

LumioPlan::Part *LumioPlan::find_(uint8_t kind, uint8_t nth) {
  for (auto &part : this->parts_) {
    if (part.kind == kind && nth-- == 0)
      return &part;
  }
  return nullptr;
}

uint8_t LumioPlan::check(const Plan &plan) {
  std::vector<uint8_t> taken;
  const uint8_t *pair = nullptr;
  uint8_t uarts = 0;
  for (uint8_t i = 0; i < plan.count; i++) {
    const auto &it = plan.parts[i];
    const auto *part = this->find_(it.kind, std::count_if(plan.parts, plan.parts + i, [&it](const Plan::Part &p) { return p.kind == it.kind; }));
    if (part == nullptr)
      return lumio_link::WRONG_VALUE;
    if ((it.pins[1] == NO_PIN) != (part->pins == 1))
      return lumio_link::BAD_PIN;
    uarts += part->uarts;
    if (part->shared && pair != nullptr) {
      if (pair[0] != it.pins[0] || pair[1] != it.pins[1])
        return lumio_link::BAD_PIN;
      continue;
    }
    if (part->shared)
      pair = it.pins;
    for (uint8_t n = 0; n < part->pins; n++) {
      const uint8_t pin = it.pins[n];
      if (std::find(this->pins_.begin(), this->pins_.end(), pin) == this->pins_.end() ||
          std::find(taken.begin(), taken.end(), pin) != taken.end())
        return lumio_link::BAD_PIN;
      taken.push_back(pin);
    }
  }
  return uarts > this->uarts_ ? lumio_link::WRONG_VALUE : 0;
}

void LumioPlan::setup() {
  auto &desk = lumio_link::plan_desk;
  desk.rules = this;
  if (!lumio_link::load_plan(desk.now) || this->check(desk.now) != 0)
    desk.now = {};  // the panel sees that it is not there, sends it again and hears why not
  std::vector<Part *> awake;
  for (uint8_t i = 0; i < desk.now.count; i++) {
    const auto &it = desk.now.parts[i];
    auto *part = this->find_(it.kind, std::count_if(awake.begin(), awake.end(), [&it](const Part *p) { return p->kind == it.kind; }));
    part->wire(it.pins);
    awake.push_back(part);
  }
  for (auto &part : this->parts_) {
    if (std::find(awake.begin(), awake.end(), &part) != awake.end())
      continue;
    for (auto *thing : part.things)
      thing->set_internal(true);
    for (auto *component : part.components) {
      const bool used = std::any_of(awake.begin(), awake.end(), [component](const Part *p) {
        return std::find(p->components.begin(), p->components.end(), component) != p->components.end();
      });
      if (!used)
        component->disable_loop();  // before its setup(): then that never comes either
    }
  }
  desk.running = true;
}

void LumioPlan::dump_config() {
  const auto &now = lumio_link::plan_desk.now;
  ESP_LOGCONFIG(TAG, "Lumio Plan %08" PRIx32 ", %u parts", now.id, now.count);
}

}  // namespace esphome::lumio_plan
