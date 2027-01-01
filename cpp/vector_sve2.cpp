#include "registry.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <iterator>
#if defined(__aarch64__) && defined(__linux__)
#include <sys/auxv.h>
#endif

namespace vector_sve2 {
using std::size_t;
#ifdef __aarch64__
using U = uint64_t;
enum class Feature { sve2, perm, i8mm };
using Operation = U (*)(U, U, U, U *);
struct Test {
  const char *name;
  Operation operation;
  Feature feature;
  U dest, lhs, rhs, expected;
};

static bool supported(Feature feature) {
#if defined(__linux__)
  if (!(getauxval(AT_HWCAP) & (1UL << 22)))
    return false;
  const auto features = getauxval(AT_HWCAP2);
  if (!(features & (1UL << 1)))
    return false;
  if (feature == Feature::perm)
    return features & (1UL << 4);
  if (feature == Feature::i8mm)
    return features & (1UL << 9);
  return true;
#else
  (void)feature;
  return false;
#endif
}

// AAPCS64 scalar PCS. The assembly functions touch caller-saved Z0..Z2,
// P0 and X0..X3 only. Duplicate three input doublewords across the active
// vector length, execute one instruction, store all bytes, and return CNTB.
// Encodings avoid requiring an SVE2-enabled compiler for baseline builds.
#define IC_NAME(index) ic_sve2_##index
#define IC_DEFINE(index, word)                                                 \
  extern "C" U IC_NAME(index)(U, U, U, U *) asm("ic_sve2_" #index);            \
  asm(".text\n.p2align 2\nic_sve2_" #index ":\n"                               \
      "hint #34\n" IC_LOAD ".inst " #word "\n" IC_STORE);
#include "vector_arm/sve2.inc"
#undef IC_DEFINE
#undef IC_NAME
#undef IC_LOAD
#undef IC_STORE

size_t count() { return std::size(tests); }
const char *name(size_t i) { return i < count() ? tests[i].name : nullptr; }
unsigned char run(size_t i) {
  if (i >= count())
    return 2;
  const auto &t = tests[i];
  if (!supported(t.feature))
    return 13;
  alignas(16) std::array<U, 32> result;
  result.fill(~t.expected);
  const auto bytes = t.operation(t.dest, t.lhs, t.rhs, result.data());
  if (bytes < 16 || bytes > sizeof(result) || bytes % 16 != 0) {
    std::fprintf(stderr, "invalid vector size %llu\n",
                 (unsigned long long)bytes);
    return 10;
  }
  for (size_t k = 0; k < result.size(); k++) {
    auto expected = k * 8 < bytes ? t.expected : ~t.expected;
    if (result[k] != expected) {
      std::fprintf(
          stderr,
          "vector bytes=%llu block=%zu expected=%016llx actual=%016llx\n",
          (unsigned long long)bytes, k, (unsigned long long)expected,
          (unsigned long long)result[k]);
      return 10;
    }
  }
  return 0;
}
#else
size_t count() { return 0; }
const char *name(size_t) { return nullptr; }
unsigned char run(size_t) { return 2; }
#endif
} // namespace vector_sve2
EXPORT_SUITE(vector_sve2);
