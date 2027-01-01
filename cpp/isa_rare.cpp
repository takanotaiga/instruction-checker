#include "registry.hpp"
#include <cstdint>
#include <cstdio>
#include <iterator>

#if defined(__aarch64__) && defined(__linux__)
#include <asm/hwcap.h>
#include <sys/auxv.h>
#elif defined(__aarch64__) && defined(__APPLE__)
#include <sys/sysctl.h>
#endif

namespace isa_rare {
using std::size_t;
#if defined(__aarch64__)
namespace {
enum class Feature { lse128, lrcpc3 };
bool available(Feature feature) {
#if defined(__APPLE__)
  const char *key = feature == Feature::lse128 ? "hw.optional.arm.FEAT_LSE128"
                                               : "hw.optional.arm.FEAT_LRCPC3";
  int present = 0;
  size_t n = sizeof(present);
  return sysctlbyname(key, &present, &n, nullptr, 0) == 0 &&
         n == sizeof(present) && present != 0;
#elif defined(__linux__)
  // Linux arm64 UAPI, including hosts with libc headers older than the kernel.
#ifdef HWCAP2_LRCPC3
  constexpr auto rcpc3 = HWCAP2_LRCPC3;
#else
  constexpr auto rcpc3 = 1ULL << 46;
#endif
#ifdef HWCAP2_LSE128
  constexpr auto lse128 = HWCAP2_LSE128;
#else
  constexpr auto lse128 = 1ULL << 47;
#endif
  return (getauxval(AT_HWCAP2) &
          (feature == Feature::lse128 ? lse128 : rcpc3)) != 0;
#else
  (void)feature;
  return false;
#endif
}

enum class Op { swap, clear, set, load, store };
using U = std::uint64_t;
using Fn = void (*)(U &, U &, void *);
// Fixed x9, x10 and [x11] operands. Encoding the instruction word removes
// dependence on assembler support for the LSE128 and RCpc3 mnemonics.
#define ENCODE(name, encoding)                                                 \
  __attribute__((noinline)) void name(U &a, U &b, void *ptr) {                 \
    asm volatile("mov x9, %0\n\tmov x10, %1\n\tmov x11, %2\n\t"                \
                 ".inst " #encoding "\n\tmov %0, x9\n\tmov %1, x10"            \
                 : "+r"(a), "+r"(b)                                            \
                 : "r"(ptr)                                                    \
                 : "x9", "x10", "x11", "memory");                              \
  }
ENCODE(swpp, 0x192a8169)
ENCODE(swppa, 0x19aa8169)
ENCODE(swppl, 0x196a8169)
ENCODE(swppal, 0x19ea8169)
ENCODE(ldclrp, 0x192a1169)
ENCODE(ldclrpa, 0x19aa1169)
ENCODE(ldclrpl, 0x196a1169)
ENCODE(ldclrpal, 0x19ea1169)
ENCODE(ldsetp, 0x192a3169)
ENCODE(ldsetpa, 0x19aa3169)
ENCODE(ldsetpl, 0x196a3169)
ENCODE(ldsetpal, 0x19ea3169)
ENCODE(ldiapp64, 0xd94a1969)
ENCODE(stilp64, 0xd90a1969)
ENCODE(ldiapp32, 0x994a1969)
ENCODE(stilp32, 0x990a1969)
#undef ENCODE

template <class T> bool exercise(Fn fn, Op op, bool alternating) {
  const T original[]{T(0xc350aaf0f010598cULL), T(0x1d7900ee80aa2e95ULL)};
  const U input[]{alternating ? 0xaaaaaaaaaaaaaaaaULL : 0ULL,
                  alternating ? 0x5555555555555555ULL : ~U(0)};
  alignas(16) T words[2]{original[0], original[1]};
  U output[]{input[0], input[1]};
  fn(output[0], output[1], words);
  for (unsigned i = 0; i < 2; ++i) {
    T expected = original[i];
    switch (op) {
    case Op::swap:
    case Op::store:
      expected = T(input[i]);
      break;
    case Op::load:
      break;
    case Op::clear:
      expected &= ~T(input[i]);
      break;
    case Op::set:
      expected |= T(input[i]);
      break;
    }
    const U reg = op == Op::store ? input[i] : U(original[i]);
    if (output[i] != reg || words[i] != expected) {
      std::fprintf(stderr,
                   "lane=%u register=0x%llx expected=0x%llx memory=0x%llx "
                   "expected=0x%llx\n",
                   i, (unsigned long long)output[i], (unsigned long long)reg,
                   (unsigned long long)words[i], (unsigned long long)expected);
      return false;
    }
  }
  return true;
}
struct Test {
  const char *id;
  Feature feature;
  Fn fn;
  Op op;
  bool word;
  bool alternating;
};
#define PAIR(name, feature, fn, op, bits)                                      \
  {"isa.arm64." #name ".pair_u" #bits ".zero_ones",                            \
   Feature::feature,                                                           \
   fn,                                                                         \
   Op::op,                                                                     \
   bits == 32,                                                                 \
   false},                                                                     \
      {"isa.arm64." #name ".pair_u" #bits ".alternating",                      \
       Feature::feature,                                                       \
       fn,                                                                     \
       Op::op,                                                                 \
       bits == 32,                                                             \
       true},
#define LSE(name, op)                                                          \
  PAIR(name, lse128, name, op, 64)                                             \
  PAIR(name##a, lse128, name##a, op, 64)                                       \
      PAIR(name##l, lse128, name##l, op, 64)                                   \
          PAIR(name##al, lse128, name##al, op, 64)
// clang-format off
constexpr Test tests[] = {
  LSE(swpp, swap)
  LSE(ldclrp, clear)
  LSE(ldsetp, set)
  PAIR(ldiapp, lrcpc3, ldiapp64, load, 64)
  PAIR(ldiapp, lrcpc3, ldiapp32, load, 32)
  PAIR(stilp, lrcpc3, stilp64, store, 64)
  PAIR(stilp, lrcpc3, stilp32, store, 32)
};
// clang-format on
#undef PAIR
#undef LSE
} // namespace
size_t count() { return std::size(tests); }
const char *name(size_t i) { return i < count() ? tests[i].id : nullptr; }
unsigned char run(size_t i) {
  if (i >= count())
    return 2;
  const Test &t = tests[i];
  if (!available(t.feature))
    return 13;
  const bool ok = t.word ? exercise<std::uint32_t>(t.fn, t.op, t.alternating)
                         : exercise<std::uint64_t>(t.fn, t.op, t.alternating);
  return ok ? 0 : 10;
}
#else
size_t count() { return 0; }
const char *name(size_t) { return nullptr; }
unsigned char run(size_t) { return 2; }
#endif
} // namespace isa_rare
EXPORT_SUITE(isa_rare);
