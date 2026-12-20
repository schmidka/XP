#include "core/RNG.h"

#include <array>

namespace xp::core {
namespace {

// Rotate a 64-bit value left by k bits.
inline uint64_t rotl(uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }

// SplitMix64: expand a single 64-bit seed into a well-mixed stream of
// 64-bit values. Used only for seeding.
class SplitMix64 {
public:
  explicit SplitMix64(uint64_t seed) : m_state(seed) {}

  uint64_t next() {
    uint64_t z = (m_state += 0x9E3779B97F4A7C15ULL);
    z          = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z          = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
  }

private:
  uint64_t m_state;
};

}  // namespace

RNG::RNG(uint64_t seed) {
  SplitMix64 sm(seed);
  for (auto& word : m_state) {
    word = sm.next();
  }
  // SplitMix64 never yields an all-zero state, but guard anyway: an
  // all-zero state would produce zeros forever.
  if (m_state[0] == 0 && m_state[1] == 0 && m_state[2] == 0 &&
      m_state[3] == 0) {
    m_state[0] = 1;
  }
}

uint64_t RNG::nextUInt64() {
  // xoshiro256**
  const uint64_t result = rotl(m_state[1] * 5, 7) * 9;
  const uint64_t t      = m_state[1] << 17;

  m_state[2] ^= m_state[0];
  m_state[3] ^= m_state[1];
  m_state[1] ^= m_state[2];
  m_state[0] ^= m_state[3];
  m_state[2] ^= t;
  m_state[3]  = rotl(m_state[3], 45);
  return result;
}

float RNG::nextFloat() {
  // Top 32 bits scaled into [0, 1). Multiplication by a power of two is
  // exact, so the result is uniform over the representable floats.
  return static_cast<float>(nextUInt32()) * (1.0f / 4294967296.0f);
}

uint32_t RNG::nextUInt32() { return static_cast<uint32_t>(nextUInt64() >> 32); }

uint32_t RNG::nextUInt32(uint32_t max) {
  // Modulo bias is negligible for the small ranges this is used with.
  return max == 0 ? 0 : nextUInt32() % max;
}

}  // namespace xp::core
