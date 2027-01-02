#pragma once
// Channel 8 (module-protocol.md §11): what is soldered to which pin. One firmware fits every set-up of a board; this says which parts
// of it are awake. Plain C++ without ESPHome, like the wire.
#include <cstddef>
#include <cstdint>

namespace esphome::lumio_link {

static constexpr uint8_t PLAN_MOST = 12, NO_PIN = 0xFF;

struct Plan {
  struct Part {
    uint8_t kind, pins[2];
  };
  uint32_t id;  // the first four bytes of the name both ends give it, 0: none
  uint8_t count;
  Part parts[PLAN_MOST];

  /// From id on, as it is on the wire. false: not one.
  bool read(const uint8_t *p, size_t length);
  bool operator==(const Plan &other) const;
};

/// Why a plan does not fit this firmware; 0: it does.
class PlanRules {
 public:
  virtual uint8_t check(const Plan &plan) = 0;
};

/// What the link and the parts of the firmware know of each other. The parts are missing in safe mode, and then so is rules.
struct PlanDesk {
  PlanRules *rules{nullptr};
  Plan now{};  // zeros: none
  bool running{false};
};
extern PlanDesk plan_desk;  // NOLINT

}  // namespace esphome::lumio_link
