#include "core/RNG.h"

#include <cmath>
#include <memory>
#include <pcg_random.hpp>

namespace xp::core {

RNG::RNG(uint64_t seed) : m_state(seed) {}

float RNG::nextFloat() {
  // Get the next value from the stream
  uint32_t x = nextUInt32();

  // Construct the bit pattern for a float in [1,2) by putting random bits in
  // the mantissa.
  uint32_t mantissa = x & 0x7fffffu;
  uint32_t exponent = 127;
  uint32_t value    = (exponent << 23) | mantissa;

  // Turn our float bit pattern into an actual float in [0,1)
  float result;
  memcpy(&result, &value, sizeof(value));
  return result - 1.0f;
}

uint32_t RNG::nextUInt32() {
  return m_state();
}

uint32_t RNG::nextUInt32(uint32_t max) {
  return m_state(max);
}

}  // namespace xp::core
