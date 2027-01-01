#include "registry.hpp"
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#if defined(__aarch64__) && defined(__APPLE__)
#include <sys/sysctl.h>
#elif defined(__aarch64__) && defined(__linux__)
#include <sys/auxv.h>
#endif

namespace vector_arm {
using std::size_t;
#ifdef __aarch64__
using U = uint64_t;
struct alignas(16) Vec {
  U lo, hi;
};
struct State {
  Vec lanes[8];
  U gp, flags, status;
};
struct Snapshot {
  uint16_t lanes[8];
  U gp, flags, status;
};
struct Feature {
  const char *apple;
  unsigned bank, bit;
};
using Fn = void (*)(State *);
struct Case {
  const char *name;
  unsigned operation, initial, expected, feature;
};
static bool supported(Feature f) {
#ifdef __APPLE__
  int present = 0;
  size_t n = sizeof(present);
  return sysctlbyname(f.apple, &present, &n, nullptr, 0) == 0 && present != 0;
#elif defined(__linux__)
  return (getauxval(f.bank == 1 ? AT_HWCAP : AT_HWCAP2) & (1UL << f.bit)) != 0;
#else
  return false;
#endif
}

// The generated word uses v0-v3, x9 and a payload at [x10]. Save the caller's
// FP environment, use round-to-nearest with traps disabled, and capture both
// status registers without executing any compiler-generated FP arithmetic.
#define ARM_INSN(word)                                                         \
  +[](State *s) {                                                              \
    asm volatile(                                                              \
        "mrs x11,fpcr\n\tmrs x12,fpsr\n\tmrs x13,nzcv\n\t"                     \
        "msr fpcr,xzr\n\tmsr fpsr,xzr\n\tldr x14,[%0,#136]\n\tmsr "            \
        "nzcv,x14\n\t"                                                         \
        "ldp q0,q1,[%0]\n\tldp q2,q3,[%0,#32]\n\tldr x9,[%0,#128]\n\tadd "     \
        "x10,%0,#64\n\t"                                                       \
        ".inst " #word "\n\t"                                                  \
        "stp q0,q1,[%0]\n\tstp q2,q3,[%0,#32]\n\tstr x9,[%0,#128]\n\t"         \
        "mrs x14,nzcv\n\tstr x14,[%0,#136]\n\tmrs x14,fpsr\n\tstr "            \
        "x14,[%0,#144]\n\t"                                                    \
        "msr fpcr,x11\n\tmsr fpsr,x12\n\tmsr nzcv,x13"                         \
        :                                                                      \
        : "r"(s)                                                               \
        : "memory", "cc", "x9", "x10", "x11", "x12", "x13", "x14", "v0", "v1", \
          "v2", "v3");                                                         \
  },
static_assert(offsetof(State, gp) == 128 && offsetof(State, flags) == 136 &&
              offsetof(State, status) == 144);
#include "vector_arm/generated.inc"
#undef ARM_INSN
size_t count() { return std::size(cases); }
const char *name(size_t i) { return i < count() ? cases[i].name : nullptr; }
unsigned char run(size_t i) {
  if (i >= count())
    return 2;
  auto &c = cases[i];
  if (c.feature && !supported(features[c.feature]))
    return 13;
  const auto &in = states[c.initial], &out = states[c.expected];
  State s{};
  for (unsigned k = 0; k < 8; k++)
    s.lanes[k] = vectors[in.lanes[k]];
  s.gp = in.gp;
  s.flags = in.flags;
  functions[c.operation](&s);
  for (unsigned k = 0; k < 8; k++) {
    Vec expected = vectors[out.lanes[k]], actual = s.lanes[k];
    if (expected.lo != actual.lo || expected.hi != actual.hi) {
      std::fprintf(
          stderr, "%s%u expected=%016llx%016llx actual=%016llx%016llx\n",
          k < 4 ? "v" : "mem", k % 4, (unsigned long long)expected.hi,
          (unsigned long long)expected.lo, (unsigned long long)actual.hi,
          (unsigned long long)actual.lo);
      return 10;
    }
  }
  if (s.gp != out.gp || s.flags != out.flags || s.status != out.status) {
    std::fprintf(stderr,
                 "x9/NZCV/FPSR expected=%llx/%llx/%llx actual=%llx/%llx/%llx\n",
                 (unsigned long long)out.gp, (unsigned long long)out.flags,
                 (unsigned long long)out.status, (unsigned long long)s.gp,
                 (unsigned long long)s.flags, (unsigned long long)s.status);
    return 10;
  }
  return 0;
}
#else
size_t count() { return 0; }
const char *name(size_t) { return nullptr; }
unsigned char run(size_t) { return 2; }
#endif
} // namespace vector_arm
EXPORT_SUITE(vector_arm);
