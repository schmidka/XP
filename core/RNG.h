#pragma once

#include <cstdint>

namespace xp::core {

//////////////////////////////////////
// RNG
//
// Based on xoshiro256**
class RNG {
public:
  RNG(uint64_t seed);
  virtual ~RNG() = default;

  // Generate float in [0, 1)
  float nextFloat();

  // Generate uint
  uint32_t nextUInt32();

  // Generate uint in [0, max)
  uint32_t nextUInt32(uint32_t max);

private:
  uint64_t nextUInt64();

  uint64_t m_state[4];
};

}  // namespace xp::core
