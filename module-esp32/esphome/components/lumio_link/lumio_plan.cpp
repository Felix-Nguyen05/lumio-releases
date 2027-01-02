#include "lumio_plan.h"
#include <cstring>

namespace esphome::lumio_link {

PlanDesk plan_desk;  // NOLINT

bool Plan::read(const uint8_t *p, size_t length) {
  if (length < 5 || p[4] > PLAN_MOST || length != 5u + p[4] * sizeof(Part))
    return false;
  *this = {};
  this->id = static_cast<uint32_t>(p[0]) << 24 | static_cast<uint32_t>(p[1]) << 16 | static_cast<uint32_t>(p[2]) << 8 | p[3];
  this->count = p[4];
  memcpy(this->parts, p + 5, this->count * sizeof(Part));
  return (this->count == 0) == (this->id == 0);
}

bool Plan::operator==(const Plan &other) const {
  return this->id == other.id && this->count == other.count &&
         memcmp(this->parts, other.parts, this->count * sizeof(Part)) == 0;
}

}  // namespace esphome::lumio_link
