#pragma once

#include <cstdint>
#include <pcg_random.hpp>

namespace xp::core {

//////////////////////////////////////
// RNG
//
// Simple random number generator
class RNG {
public:
  RNG(uint64_t seqNr);
  virtual ~RNG() = default;

  // Generate float in [0, 1)
  float nextFloat();

  // Generate uint
  uint32_t nextUInt32();

  // Generate uint in [0, max)
  uint32_t nextUInt32(uint32_t max);

private:
  pcg32_fast m_state;
};

}  // namespace xp::core
