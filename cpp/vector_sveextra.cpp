#include "registry.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#if defined(__linux__) && defined(__aarch64__)
#include <asm/hwcap.h>
#include <sys/auxv.h>
#endif
namespace vector_sveextra {
using std::size_t;
#ifdef __aarch64__
namespace {
enum class Gate { Cpa, Sve21, Sve22, Lut };
bool available(Gate gate) {
#if defined(__linux__)
  const auto hw = getauxval(AT_HWCAP), hw2 = getauxval(AT_HWCAP2);
  if (!(hw & (1UL << 22)))
    return false;
  switch (gate) {
  case Gate::Sve21:
    return hw2 & (1UL << 36);
  case Gate::Sve22:
    return hw & (1UL << 41);
  case Gate::Lut:
    return (hw2 & (1UL << 1)) && (hw2 & (1UL << 49));
  case Gate::Cpa:
    // SVE alone does not imply checked pointer arithmetic. Do not infer CPA
    // from a CPU model or a different extension.
#ifdef HWCAP_CPA
    return hw & HWCAP_CPA;
#elif defined(HWCAP2_CPA)
    return hw2 & HWCAP2_CPA;
#else
    return false;
#endif
  }
#else
  (void)gate;
#endif
  return false;
}
using Byte = std::uint8_t;
using U = std::uint64_t;
struct alignas(64) State {
  std::array<Byte, 4 * 256> z{};
  std::array<Byte, 32> p{};
  U index{};
};
enum class Op {
  addpt,
  madpt,
  mlapt,
  subpt,
  addqv,
  andqv,
  eorqv,
  orqv,
  smaxqv,
  sminqv,
  umaxqv,
  uminqv,
  luti2,
  luti4,
  tblq,
  tbxq,
  extq,
  dupq,
  uzpq1,
  uzpq2,
  zipq1,
  zipq2,
  pmov,
  pext,
  psel,
  firstp,
  lastp,
  expand,
  sclamp,
  uclamp,
  sqcvtn,
  sqcvtun,
  uqcvtn,
  sqrshrn,
  sqrshrun,
  uqrshrn
};
struct Test {
  const char *name;
  Op op;
  Gate gate;
  void (*execute)(State &);
};
__attribute__((noinline)) size_t bytes() {
  size_t vl;
  asm volatile(".inst 0x0420e3e9\n\tmov %0,x9" : "=r"(vl)::"x9");
  return vl;
}
// Preload Z0..3 and P0, then capture Z0, P2 and X12. Only PEXT needs
// PTRUE PN8.B, which must never appear in a baseline SVE setup.
#define NORMAL ""
#define COUNTER ".inst 0x25207810\n\t"
#define ROW(name, gate, form, word, setup)                                     \
  {"simd.arm64.sve." #name "." #form ".pattern", Op::name, Gate::gate,         \
   +[](State &s) {                                                             \
     asm volatile("mov x10,%1\n\tmov x11,%2\n\tmov x12,xzr\n\t"                \
                  ".inst 0x85804140\n\t.inst 0x85804541\n\t.inst "             \
                  "0x85804942\n\t.inst 0x85804d43\n\t"                         \
                  ".inst 0x2518e3e0\n\t.inst 0x2518e402\n\t" setup             \
                  ".inst " #word "\n\t"                                        \
                  ".inst 0xe5804140\n\t.inst 0xe5800162\n\tmov %0,x12"         \
                  : "=r"(s.index)                                              \
                  : "r"(s.z.data()), "r"(s.p.data())                           \
                  : "memory", "x10", "x11", "x12", "v0", "v1", "v2", "v3");    \
   }},
// clang-format off
const Test cases[]={
  ROW(addpt, Cpa, u64, 0x04e20820, NORMAL) // addpt z0.d, z1.d, z2.d
  ROW(madpt, Cpa, u64, 0x44c1d840, NORMAL) // madpt z0.d, z1.d, z2.d
  ROW(mlapt, Cpa, u64, 0x44c2d020, NORMAL) // mlapt z0.d, z1.d, z2.d
  ROW(subpt, Cpa, u64, 0x04e20c20, NORMAL) // subpt z0.d, z1.d, z2.d
  ROW(addqv, Sve21, bytes, 0x04052020, NORMAL) // addqv v0.16b, p0, z1.b
  ROW(andqv, Sve21, bytes, 0x041e2020, NORMAL) // andqv v0.16b, p0, z1.b
  ROW(eorqv, Sve21, bytes, 0x041d2020, NORMAL) // eorqv v0.16b, p0, z1.b
  ROW(orqv, Sve21, bytes, 0x041c2020, NORMAL) // orqv v0.16b, p0, z1.b
  ROW(smaxqv, Sve21, bytes, 0x040c2020, NORMAL) // smaxqv v0.16b, p0, z1.b
  ROW(sminqv, Sve21, bytes, 0x040e2020, NORMAL) // sminqv v0.16b, p0, z1.b
  ROW(umaxqv, Sve21, bytes, 0x040d2020, NORMAL) // umaxqv v0.16b, p0, z1.b
  ROW(uminqv, Sve21, bytes, 0x040f2020, NORMAL) // uminqv v0.16b, p0, z1.b
  ROW(luti2, Lut, bytes, 0x4522b020, NORMAL) // luti2 z0.b, { z1.b }, z2[0]
  ROW(luti4, Lut, bytes, 0x4562a420, NORMAL) // luti4 z0.b, { z1.b }, z2[0]
  ROW(tblq, Sve21, bytes, 0x4402f820, NORMAL) // tblq z0.b, { z1.b }, z2.b
  ROW(tbxq, Sve21, bytes, 0x05223420, NORMAL) // tbxq z0.b, z1.b, z2.b
  ROW(extq, Sve21, bytes, 0x05652440, NORMAL) // extq z0.b, z0.b, z2.b, #0x5
  ROW(dupq, Sve21, bytes, 0x05272420, NORMAL) // dupq z0.b, z1.b[3]
  ROW(uzpq1, Sve21, bytes, 0x4402e820, NORMAL) // uzpq1 z0.b, z1.b, z2.b
  ROW(uzpq2, Sve21, bytes, 0x4402ec20, NORMAL) // uzpq2 z0.b, z1.b, z2.b
  ROW(zipq1, Sve21, bytes, 0x4402e020, NORMAL) // zipq1 z0.b, z1.b, z2.b
  ROW(zipq2, Sve21, bytes, 0x4402e420, NORMAL) // zipq2 z0.b, z1.b, z2.b
  ROW(pmov, Sve21, bytes, 0x052b3800, NORMAL) // pmov z0, p0.b
  ROW(pext, Sve21, bytes, 0x25207012, COUNTER) // pext p2.b, pn8[0]
  ROW(psel, Sve21, bytes, 0x25244002, NORMAL) // psel p2, p0, p0.b[w12, 0]
  ROW(firstp, Sve22, bytes, 0x2521800c, NORMAL) // firstp x12, p0, p0.b
  ROW(lastp, Sve22, bytes, 0x2522800c, NORMAL) // lastp x12, p0, p0.b
  ROW(expand, Sve22, bytes, 0x05318020, NORMAL) // expand z0.b, p0, z1.b
  ROW(sclamp, Sve21, bytes, 0x4402c020, NORMAL) // sclamp z0.b, z1.b, z2.b
  ROW(uclamp, Sve21, bytes, 0x4402c420, NORMAL) // uclamp z0.b, z1.b, z2.b
  ROW(sqcvtn, Sve21, s32_to_h, 0x45314040, NORMAL) // sqcvtn z0.h, { z2.s, z3.s }
  ROW(sqcvtun, Sve21, s32_to_h, 0x45315040, NORMAL) // sqcvtun z0.h, { z2.s, z3.s }
  ROW(uqcvtn, Sve21, s32_to_h, 0x45314840, NORMAL) // uqcvtn z0.h, { z2.s, z3.s }
  ROW(sqrshrn, Sve21, s32_to_h, 0x45be2840, NORMAL) // sqrshrn z0.h, { z2.s, z3.s }, #0x2
  ROW(sqrshrun, Sve21, s32_to_h, 0x45be0840, NORMAL) // sqrshrun z0.h, { z2.s, z3.s }, #0x2
  ROW(uqrshrn, Sve21, s32_to_h, 0x45be3840, NORMAL) // uqrshrn z0.h, { z2.s, z3.s }, #0x2
};
// clang-format on
#undef ROW
#undef NORMAL
#undef COUNTER

void initialize(Op op, State &s, size_t vl) {
  for (unsigned i = 0; i < 4 * vl; i++)
    s.z[i] = Byte(71 * i + 31 + i / 256);
  for (unsigned i = 0; i < vl; i++) {
    if (op == Op::tblq || op == Op::tbxq)
      s.z[2 * vl + i] = Byte((i * 5) % 21);
    if (op == Op::sclamp || op == Op::uclamp) {
      s.z[vl + i] = 12;
      s.z[vl * 2 + i] = 93;
    }
  }
  if (op <= Op::subpt) {
    for (size_t i = 0; i < vl; i += 8) {
      U x = 3, y = 101 + i, z = 7;
      std::memcpy(s.z.data() + i, &x, 8);
      std::memcpy(s.z.data() + vl + i, &y, 8);
      std::memcpy(s.z.data() + 2 * vl + i, &z, 8);
    }
  }
}
void reference(Op op, State &s, size_t vl) {
  auto before = s.z;
  const auto *d = before.data(), *a = d + vl, *b = a + vl;
  auto *out = s.z.data();
  if (op <= Op::subpt) {
    for (size_t i = 0; i < vl; i += 8) {
      U x, y, z;
      std::memcpy(&x, d + i, 8);
      std::memcpy(&y, a + i, 8);
      std::memcpy(&z, b + i, 8);
      U result = op == Op::addpt   ? y + z
                 : op == Op::subpt ? y - z
                 : op == Op::madpt ? x * y + z
                                   : x + y * z;
      std::memcpy(out + i, &result, 8);
    }
    return;
  }
  if (op >= Op::addqv && op <= Op::uminqv) {
    std::memset(out, 0, vl);
    for (size_t j = 0; j < 16; ++j) {
      Byte r = a[j];
      for (size_t i = j + 16; i < vl; i += 16) {
        Byte x = a[i];
        switch (op) {
        case Op::addqv:
          r += x;
          break;
        case Op::andqv:
          r &= x;
          break;
        case Op::eorqv:
          r ^= x;
          break;
        case Op::orqv:
          r |= x;
          break;
        case Op::smaxqv:
          r = std::max(int8_t(r), int8_t(x));
          break;
        case Op::sminqv:
          r = std::min(int8_t(r), int8_t(x));
          break;
        case Op::umaxqv:
          r = std::max(r, x);
          break;
        case Op::uminqv:
          r = std::min(r, x);
          break;
        default:
          break;
        }
      }
      out[j] = r;
    }
    return;
  }
  if (op == Op::firstp || op == Op::lastp) {
    s.index = op == Op::firstp ? 0 : vl - 1;
    return;
  }
  if (op == Op::pext || op == Op::psel) {
    std::memset(s.p.data(), 0xff, vl / 8);
    return;
  }
  if (op >= Op::sqcvtn) {
    bool input_signed = op != Op::uqcvtn && op != Op::uqrshrn;
    bool output_signed = op == Op::sqcvtn || op == Op::sqrshrn;
    for (size_t j = 0; j < vl / 2; ++j) {
      uint32_t bits;
      std::memcpy(&bits, b + (j % 2) * vl + (j / 2) * 4, 4);
      int64_t n = input_signed ? int64_t(int32_t(bits)) : int64_t(bits);
      if (op >= Op::sqrshrn)
        n = (n + 2) >> 2;
      auto value = uint16_t(std::clamp<int64_t>(n, output_signed ? -32768 : 0,
                                                output_signed ? 32767 : 65535));
      std::memcpy(out + j * 2, &value, 2);
    }
    return;
  }
  for (size_t j = 0; j < vl; ++j) {
    size_t base = j & ~size_t(15), k = j % 16;
    switch (op) {
    case Op::luti2:
      out[j] = a[(b[j / 4] >> (2 * (j % 4))) & 3];
      break;
    case Op::luti4:
      out[j] = a[(b[j / 2] >> (4 * (j % 2))) & 15];
      break;
    case Op::tblq:
    case Op::tbxq:
      out[j] = b[j] < 16 ? a[base + b[j]] : (op == Op::tblq ? 0 : d[j]);
      break;
    case Op::extq:
      out[j] = k < 11 ? d[j + 5] : b[j - 11];
      break;
    case Op::dupq:
      out[j] = a[base + 3];
      break;
    case Op::uzpq1:
    case Op::uzpq2:
      out[j] = (k < 8 ? a : b)[base + 2 * (k % 8) + (op == Op::uzpq2)];
      break;
    case Op::zipq1:
    case Op::zipq2:
      out[j] = (k % 2 ? b : a)[base + k / 2 + (op == Op::zipq2 ? 8 : 0)];
      break;
    case Op::pmov:
      out[j] = j < vl / 8 ? 255 : 0;
      break;
    case Op::expand:
      out[j] = a[j];
      break;
    case Op::sclamp:
      out[j] = std::clamp<int>(int8_t(d[j]), a[j], b[j]);
      break;
    case Op::uclamp:
      out[j] = std::clamp(d[j], a[j], b[j]);
      break;
    default:
      break;
    }
  }
}
} // namespace
size_t count() { return std::size(cases); }
const char *name(size_t i) { return i < count() ? cases[i].name : nullptr; }
unsigned char run(size_t i) {
  if (i >= count())
    return 2;
  auto &t = cases[i];
  if (!available(t.gate))
    return 13;
  size_t vl = bytes();
  if (!vl || vl > 256 || vl % 16)
    return 10;
  State s{};
  initialize(t.op, s, vl);
  State expected = s;
  reference(t.op, expected, vl);
  t.execute(s);
  for (size_t j = 0; j < vl; ++j)
    if (s.z[j] != expected.z[j]) {
      std::fprintf(stderr, "z0[%zu] VL=%zu expected=%u actual=%u\n", j, vl,
                   unsigned(expected.z[j]), unsigned(s.z[j]));
      return 10;
    }
  if (s.p != expected.p || s.index != expected.index) {
    std::fprintf(
        stderr, "VL=%zu predicate_match=%u index expected=%llu actual=%llu\n",
        vl, unsigned(s.p == expected.p), (unsigned long long)expected.index,
        (unsigned long long)s.index);
    return 10;
  }
  return 0;
}
#else
size_t count() { return 0; }
const char *name(size_t) { return nullptr; }
unsigned char run(size_t) { return 2; }
#endif
} // namespace vector_sveextra
EXPORT_SUITE(vector_sveextra);
