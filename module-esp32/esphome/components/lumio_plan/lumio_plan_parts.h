#pragma once
#include "esphome/components/lumio_link/lumio_plan.h"
#include "esphome/core/component.h"
#include "esphome/core/entity_base.h"
#include <vector>

namespace esphome::lumio_plan {

class LumioPlan final : public Component, public lumio_link::PlanRules {
 public:
  void set_pins(std::vector<uint8_t> pins) { this->pins_ = std::move(pins); }
  void set_uarts(uint8_t uarts) { this->uarts_ = uarts; }
  void add_part(uint8_t kind, uint8_t pins, uint8_t uarts, bool shared, std::vector<Component *> components,
                std::vector<EntityBase *> things, void (*wire)(const uint8_t *)) {
    this->parts_.push_back({std::move(components), std::move(things), wire, kind, pins, uarts, shared});
  }
  // Before the first of the parts, which are buses.
  float get_setup_priority() const override { return setup_priority::BUS + 50.0f; }
  void setup() override;
  void dump_config() override;
  uint8_t check(const lumio_link::Plan &plan) override;

 protected:
  struct Part {
    std::vector<Component *> components;
    std::vector<EntityBase *> things;
    void (*wire)(const uint8_t *);
    uint8_t kind, pins, uarts;
    bool shared;  // with the others of these, on the same two pins
  };
  /// The nth of a kind, nullptr when this firmware has no more of it.
  Part *find_(uint8_t kind, uint8_t nth);

  std::vector<Part> parts_;
  std::vector<uint8_t> pins_;  // the ones that are free on this board
  uint8_t uarts_{0};           // for parts
};

}  // namespace esphome::lumio_plan
