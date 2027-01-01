#include "registry.hpp"
#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#if defined(__aarch64__) && defined(__linux__)
#include <sys/auxv.h>
#endif

namespace vector_svefp {
using std::size_t;
#if defined(__aarch64__)
namespace {
using Word = uint64_t;
enum class Feature { Sve2, Sve2p1, Sve2p2, AbsMax, BF16, B16, BScale, Fp8, Fp8Fma, Fp8Dot };
constexpr bool fp8(Feature f) {
  return f == Feature::Fp8 || f == Feature::Fp8Fma || f == Feature::Fp8Dot;
}
bool available(Feature f) {
#if defined(__linux__)
  // Linux arch/arm64/include/uapi/asm/hwcap.h. Use bit positions so building
  // with a pre-SVE2 SDK doesn't mask newer guest-visible capabilities.
  auto a = getauxval(AT_HWCAP), b = getauxval(AT_HWCAP2);
  if (!(a & (1UL << 22)))
    return false;
  if (f == Feature::BF16)
    return b & (1UL << 12);
  if (!(b & (1UL << 1)))
    return false;
  if (fp8(f)) {
    // FPMR=0 selects default source/destination formats and no scaling.
    // 0x40 encodes +2 in both standardized formats.
    if (!(b & (1UL << 48)) || !(b & (1UL << 51)) || !(b & (1UL << 55)) || !(b & (1UL << 56)))
      return false;
    if (f == Feature::Fp8Fma)
      return b & (1UL << 52);
    if (f == Feature::Fp8Dot)
      return b & (1UL << 53);
    return true;
  }
  switch (f) {
  case Feature::Sve2:
    return true;
  case Feature::Sve2p1:
    return b & (1UL << 36);
  case Feature::Sve2p2:
    return a & (1UL << 41);
  case Feature::AbsMax:
    return b & (1UL << 50);
  case Feature::B16:
    return b & (1UL << 45);
  case Feature::BScale:
    return a & (1UL << 40);
  default:
    return false;
  }
#else
  (void)f;
  return false;
#endif
}

// Inputs are small exact values (3.75 for FRINT). A 32-bit pattern
// repeats in each register, except for the double-precision narrowing cases.
// QV reductions write a single 128-bit V register regardless of runtime VL.
constexpr Word F8 = 0x40404040, H2 = 0x40004000;
constexpr Word B2 = 0x40004000, B4 = 0x40804080, B6 = 0x40c040c0, B8 = 0x41004100;
constexpr Word S2 = 0x40000000, S4 = 0x40800000, S6 = 0x40c00000, S8 = 0x41000000, S16 = 0x41800000;
constexpr Word D2 = 0x4000000000000000ull, Sum = UINT64_MAX;
using Buffer = std::array<uint8_t, 256>;
struct alignas(64) Bank {
  Buffer z0, z1, z2;
};
struct Test {
  const char *id[2];
  Feature feature;
  Word d, n, m, expected;
  unsigned unit, limit;
  void (*execute)(Bank &);
};
struct Environment {
  Word control, status, mode{};
  bool has_mode;
  explicit Environment(bool f) : has_mode(f) {
    asm volatile("mrs %0, fpcr\n\tmrs %1, fpsr\n\tmsr fpcr,xzr\n\tmsr fpsr,xzr\n\tisb"
                 : "=r"(control), "=r"(status)::"memory");
    if (has_mode) {
      asm volatile(".inst 0xd53b444c\n\tmov %0,x12\n\t.inst 0xd51b445f\n\tisb"
                   : "=r"(mode)::"memory", "x12");
    }
  }
  ~Environment() {
    if (has_mode)
      asm volatile("mov x12,%0\n\t.inst 0xd51b444c\n\tisb" ::"r"(mode) : "x12", "memory");
    asm volatile("msr fpcr,%0\n\tmsr fpsr,%1\n\tisb" ::"r"(control), "r"(status) : "memory");
  }
};
__attribute__((noinline)) size_t vector_bytes() {
  size_t n;
  asm volatile(".inst 0x0420e3e9\n\tmov %0,x9" : "=r"(n)::"x9");
  return n;
}
// PTRUE P0.B; LDR Z0,[X9]; LDR Z1,[X10]; LDR Z2,[X11]; LDR Z3,[X11];
// instruction; STR Z0,[X9]. No streaming mode or ZA required. The instruction
// words were assembled and decoded with clang/llvm-objdump using SVE2.2,
// BF16, SVE-B16B16, SVE-BFSCALE, FAMINMAX, FP8, FP8FMA and FP8DOT4.
#define CASE(op, cap, d, n, m, w, unit, limit, encoding)                                           \
  {{"simd.arm64.sve." #op ".vector.exact", "simd.arm64.sve." #op ".vector.zero"},                  \
   Feature::cap,                                                                                   \
   d,                                                                                              \
   n,                                                                                              \
   m,                                                                                              \
   w,                                                                                              \
   unit,                                                                                           \
   limit,                                                                                          \
   +[](Bank &bank) {                                                                               \
     asm volatile("mov x9,%0\n\tmov x10,%1\n\tmov x11,%2\n\t"                                      \
                  ".inst 0x2518e3e0\n\t.inst 0x85804120\n\t.inst 0x85804141\n\t"                   \
                  ".inst 0x85804162\n\t.inst 0x85804163\n\t.inst " #encoding                       \
                  "\n\t.inst 0xe5804120" ::"r"(bank.z0.data()),                                    \
                  "r"(bank.z1.data()), "r"(bank.z2.data())                                         \
                  : "x9", "x10", "x11", "v0", "v1", "v2", "v3", "memory");                         \
   }},
constexpr Test tests[] = {
    CASE(bf1cvt, Fp8, 0, F8, 0, B2, 2, 0, 0x65083820)              // bf1cvt z0.h, z1.b
    CASE(bf1cvtlt, Fp8, 0, F8, 0, B2, 2, 0, 0x65093820)            // bf1cvtlt z0.h, z1.b
    CASE(bf2cvt, Fp8, 0, F8, 0, B2, 2, 0, 0x65083c20)              // bf2cvt z0.h, z1.b
    CASE(bf2cvtlt, Fp8, 0, F8, 0, B2, 2, 0, 0x65093c20)            // bf2cvtlt z0.h, z1.b
    CASE(bfadd, B16, B4, B2, 0, B6, 2, 0, 0x65008020)              // bfadd z0.h, p0/m, z0.h, z1.h
    CASE(bfclamp, B16, B8, B2, B4, B4, 2, 0, 0x64222420)           // bfclamp z0.h, z1.h, z2.h
    CASE(bfcvt, BF16, 0, S2, 0, 0x00004000, 4, 0, 0x658aa020)      // bfcvt z0.h, p0/m, z1.s
    CASE(bfcvtn, Fp8, 0, 0, B2, F8, 1, 0, 0x650a3840)              // bfcvtn z0.b, {z2.h, z3.h}
    CASE(bfcvtnt, BF16, 0, S2, 0, 0x40000000, 4, 0, 0x648aa020)    // bfcvtnt z0.h, p0/m, z1.s
    CASE(bfdot, BF16, 0, B2, B2, S8, 4, 0, 0x64628020)             // bfdot z0.s, z1.h, z2.h
    CASE(bfmax, B16, B2, B4, 0, B4, 2, 0, 0x65068020)              // bfmax z0.h, p0/m, z0.h, z1.h
    CASE(bfmaxnm, B16, B2, B4, 0, B4, 2, 0, 0x65048020)            // bfmaxnm z0.h, p0/m, z0.h, z1.h
    CASE(bfmin, B16, B4, B2, 0, B2, 2, 0, 0x65078020)              // bfmin z0.h, p0/m, z0.h, z1.h
    CASE(bfminnm, B16, B4, B2, 0, B2, 2, 0, 0x65058020)            // bfminnm z0.h, p0/m, z0.h, z1.h
    CASE(bfmla, B16, B2, B2, B2, B6, 2, 0, 0x65220020)             // bfmla z0.h, p0/m, z1.h, z2.h
    CASE(bfmlalb, BF16, S2, B2, B2, S6, 4, 0, 0x64e28020)          // bfmlalb z0.s, z1.h, z2.h
    CASE(bfmlalt, BF16, S2, B2, B2, S6, 4, 0, 0x64e28420)          // bfmlalt z0.s, z1.h, z2.h
    CASE(bfmls, B16, B6, B2, B2, B2, 2, 0, 0x65222020)             // bfmls z0.h, p0/m, z1.h, z2.h
    CASE(bfmlslb, Sve2p1, S6, B2, B2, S2, 4, 0, 0x64e2a020)        // bfmlslb z0.s, z1.h, z2.h
    CASE(bfmlslt, Sve2p1, S6, B2, B2, S2, 4, 0, 0x64e2a420)        // bfmlslt z0.s, z1.h, z2.h
    CASE(bfmul, B16, B4, B2, 0, B8, 2, 0, 0x65028020)              // bfmul z0.h, p0/m, z0.h, z1.h
    CASE(bfscale, BScale, B2, 0x00010001, 0, B4, 2, 0, 0x65098020) // bfscale z0.h, p0/m, z0.h, z1.h
    CASE(bfsub, B16, B4, B2, 0, B2, 2, 0, 0x65018020)              // bfsub z0.h, p0/m, z0.h, z1.h
    CASE(f1cvt, Fp8, 0, F8, 0, H2, 2, 0, 0x65083020)               // f1cvt z0.h, z1.b
    CASE(f1cvtlt, Fp8, 0, F8, 0, H2, 2, 0, 0x65093020)             // f1cvtlt z0.h, z1.b
    CASE(f2cvt, Fp8, 0, F8, 0, H2, 2, 0, 0x65083420)               // f2cvt z0.h, z1.b
    CASE(f2cvtlt, Fp8, 0, F8, 0, H2, 2, 0, 0x65093420)             // f2cvtlt z0.h, z1.b
    CASE(faddqv, Sve2p1, 0, S2, 0, Sum, 4, 16, 0x6490a020)         // faddqv v0.4s, p0, z1.s
    CASE(famax, AbsMax, S2, S4, 0, S4, 4, 0, 0x658e8020)           // famax z0.s, p0/m, z0.s, z1.s
    CASE(famin, AbsMax, S4, S2, 0, S2, 4, 0, 0x658f8020)           // famin z0.s, p0/m, z0.s, z1.s
    CASE(fclamp, Sve2p1, S8, S2, S4, S4, 4, 0, 0x64a22420)         // fclamp z0.s, z1.s, z2.s
    CASE(fcvtlt, Sve2, 0, H2, 0, S2, 4, 0, 0x6489a020)             // fcvtlt z0.s, p0/m, z1.h
    CASE(fcvtn, Fp8, 0, 0, H2, F8, 1, 0, 0x650a3040)               // fcvtn z0.b, {z2.h, z3.h}
    CASE(fcvtnb, Fp8, 0, 0, S2, 0x00400040, 4, 0, 0x650a3440)      // fcvtnb z0.b, {z2.s, z3.s}
    CASE(fcvtnt, Sve2, 0, S2, 0, 0x40000000, 4, 0, 0x6488a020)     // fcvtnt z0.h, p0/m, z1.s
    CASE(fcvtx, Sve2, 0, D2, 0, S2, 8, 0, 0x650aa020)              // fcvtx z0.s, p0/m, z1.d
    CASE(fcvtxnt, Sve2, 0, D2, 0, D2, 8, 0, 0x640aa020)            // fcvtxnt z0.s, p0/m, z1.d
    CASE(fdot, Fp8Dot, 0, F8, F8, S16, 4, 0, 0x64628420)           // fdot z0.s, z1.b, z2.b
    CASE(flogb, Sve2, 0, S8, 0, 3, 4, 0, 0x651ca020)               // flogb z0.s, p0/m, z1.s
    CASE(fmaxnmqv, Sve2p1, 0, S2, 0, S2, 4, 16, 0x6494a020)        // fmaxnmqv v0.4s, p0, z1.s
    CASE(fmaxqv, Sve2p1, 0, S2, 0, S2, 4, 16, 0x6496a020)          // fmaxqv v0.4s, p0, z1.s
    CASE(fminnmqv, Sve2p1, 0, S2, 0, S2, 4, 16, 0x6495a020)        // fminnmqv v0.4s, p0, z1.s
    CASE(fminqv, Sve2p1, 0, S2, 0, S2, 4, 16, 0x6497a020)          // fminqv v0.4s, p0, z1.s
    CASE(fmlalb, Sve2, S2, H2, H2, S6, 4, 0, 0x64a28020)           // fmlalb z0.s, z1.h, z2.h
    CASE(fmlallbb, Fp8Fma, 0, F8, F8, S4, 4, 0, 0x64228820)        // fmlallbb z0.s, z1.b, z2.b
    CASE(fmlallbt, Fp8Fma, 0, F8, F8, S4, 4, 0, 0x64229820)        // fmlallbt z0.s, z1.b, z2.b
    CASE(fmlalltb, Fp8Fma, 0, F8, F8, S4, 4, 0, 0x6422a820)        // fmlalltb z0.s, z1.b, z2.b
    CASE(fmlalltt, Fp8Fma, 0, F8, F8, S4, 4, 0, 0x6422b820)        // fmlalltt z0.s, z1.b, z2.b
    CASE(fmlalt, Sve2, S2, H2, H2, S6, 4, 0, 0x64a28420)           // fmlalt z0.s, z1.h, z2.h
    CASE(fmlslb, Sve2, S6, H2, H2, S2, 4, 0, 0x64a2a020)           // fmlslb z0.s, z1.h, z2.h
    CASE(fmlslt, Sve2, S6, H2, H2, S2, 4, 0, 0x64a2a420)           // fmlslt z0.s, z1.h, z2.h
    CASE(frint32x, Sve2p2, 0, 0x40700000, 0, S4, 4, 0, 0x6511a020) // frint32x z0.s, p0/m, z1.s
    CASE(frint32z, Sve2p2, 0, 0x40700000, 0, 0x40400000, 4, 0,
         0x6510a020)                                               // frint32z z0.s, p0/m, z1.s
    CASE(frint64x, Sve2p2, 0, 0x40700000, 0, S4, 4, 0, 0x6515a020) // frint64x z0.s, p0/m, z1.s
    CASE(frint64z, Sve2p2, 0, 0x40700000, 0, 0x40400000, 4, 0,
         0x6514a020) // frint64z z0.s, p0/m, z1.s
};
#undef CASE
void fill(Buffer &b, Word value, unsigned bytes) {
  for (unsigned i = 0; i < b.size(); ++i)
    b[i] = static_cast<uint8_t>(value >> (8 * (i % bytes)));
}
} // namespace
size_t count() { return 2 * std::size(tests); }
const char *name(size_t i) { return i < count() ? tests[i / 2].id[i % 2] : nullptr; }
unsigned char run(size_t i) {
  if (i >= count())
    return 2;
  const auto &t = tests[i / 2];
  if (!available(t.feature))
    return 13;
  const auto vl = vector_bytes();
  if (vl == 0 || vl > 256 || vl % 16 != 0)
    return 10;
  Bank bank{};
  Buffer expected{};
  unsigned bytes = t.unit == 8 ? 8 : 4;
  if (i % 2 == 0) {
    fill(bank.z0, t.d, bytes);
    fill(bank.z1, t.n, bytes);
    fill(bank.z2, t.m, bytes);
    Word result = t.expected;
    if (result == Sum)
      result = std::bit_cast<uint32_t>(float(2 * (vl / 16)));
    fill(expected, result, bytes);
  } else if (t.expected == 3) {
    // FLOGB returns INT_MIN on zero, not a floating infinity.
    fill(expected, 0x80000000, 4);
  }
  {
    Environment saved(fp8(t.feature));
    t.execute(bank);
  }
  const size_t limit = t.limit ? t.limit : vl;
  for (size_t j = 0; j < limit; ++j)
    if (bank.z0[j] != expected[j]) {
      std::fprintf(stderr, "VL=%zu byte=%zu expected=0x%02x actual=0x%02x", vl, j,
                   unsigned(expected[j]), unsigned(bank.z0[j]));
      return 10;
    }
  return 0;
}
#else
size_t count() { return 0; }
const char *name(size_t) { return nullptr; }
unsigned char run(size_t) { return 2; }
#endif
} // namespace vector_svefp
EXPORT_SUITE(vector_svefp);
