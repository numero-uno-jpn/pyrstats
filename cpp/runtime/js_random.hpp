// Math.random as V8 computes it, so that a seeded JavaScript run (`node --random_seed=N`) and a port give the same
// sequence. Self-contained: this header is also the specification for ports to other languages.
//
// V8 (src/numbers/math-random.cc, src/base/utils/random-number-generator.h):
//   state      two 64-bit words s0, s1 (xorshift128+)
//   seeding    s0 = MurmurHash3(seed), s1 = MurmurHash3(~seed), where seed is the 64-bit two's complement of the
//              integer given to --random_seed (without the flag, V8 takes it from the OS: not reproducible)
//   step       t = s0; s = s1; s0 = s; t ^= t << 23; t ^= t >> 17; t ^= s; t ^= s >> 26; s1 = t
//   to double  (s0 + s1) >> 11 (the new state's sum, 53 bits) divided by 2^53 -> a value in [0, 1)
//   cache      64 values are generated at once (step, then to double, 64 times) and handed out from the
//              LAST one to the first; when the cache is empty, 64 more are generated. So the first Math.random()
//              of a context is the 64th value generated.
// Checked against node 26 with --random_seed=42, 1, -7, 123456789 and 2147483647 (200 values each, bit for bit:
// tools/ts2cpp/PROGRESS.md, B-10).
#pragma once

#include <cstdint>
#include <cstring>

namespace js::v8random {

inline std::uint64_t murmur_hash3(std::uint64_t h) {
  h ^= h >> 33;
  h *= 0xFF51AFD7ED558CCDULL;
  h ^= h >> 33;
  h *= 0xC4CEB9FE1A85EC53ULL;
  h ^= h >> 33;
  return h;
}

class Generator {
 public:
  static constexpr int kCacheSize = 64;

  // The generator of a fresh context seeded as `node --random_seed=<seed>`
  explicit Generator(std::int64_t seed = 0) { seed_with(seed); }

  void seed_with(std::int64_t seed) {
    std::uint64_t s;
    std::memcpy(&s, &seed, 8);
    s0_ = murmur_hash3(s);
    s1_ = murmur_hash3(~s);
    index_ = 0;  // (empty: the first call fills the cache)
  }

  // Math.random()
  double next() {
    if (index_ == 0) refill();
    return cache_[--index_];
  }

  std::uint64_t s0() const { return s0_; }
  std::uint64_t s1() const { return s1_; }

 private:
  void step() {
    std::uint64_t t = s0_;
    std::uint64_t s = s1_;
    s0_ = s;
    t ^= t << 23;
    t ^= t >> 17;
    t ^= s;
    t ^= s >> 26;
    s1_ = t;
  }
  static double to_double(std::uint64_t state0, std::uint64_t state1) {
    return static_cast<double>((state0 + state1) >> 11) / 9007199254740992.0;  // 2^53
  }
  void refill() {
    for (int i = 0; i < kCacheSize; ++i) {
      step();
      cache_[i] = to_double(s0_, s1_);
    }
    index_ = kCacheSize;
  }

  std::uint64_t s0_ = 0, s1_ = 0;
  double cache_[kCacheSize] = {};
  int index_ = 0;
};

}  // namespace js::v8random
