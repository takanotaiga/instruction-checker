#include "registry.hpp"
#include "simd.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#if defined(__x86_64__)
#include <cpuid.h>
#elif defined(__linux__)
#include <sys/prctl.h>
#endif

namespace vreg {
using std::size_t;
enum class Gate { Neon, Sve, Sse2, Avx, Avx512, Avx512vl, Avx512bw, Mmx, X87 };
enum class Bank {
  B,
  H,
  S,
  D,
  Q,
  Not,
  Z,
  P,
  Ffr,
  Xmm,
  Ymm,
  Zmm,
  Legacy,
  Vex,
  Evex128,
  Evex256,
  Mask,
  Mask64,
  Mmx,
  X87
};
#include "vreg_decl.inc"
struct Case {
  const char *name;
  Gate gate;
  Bank bank;
  size_t index;
  bool store;
  void (*run)(const unsigned char *, unsigned char *);
};
constexpr Case cases[] = {
#include "vreg_cases.inc"
};
size_t count() { return std::size(cases); }
const char *name(size_t i) { return cases[i].name; }
static bool available(Gate g) {
#ifdef __x86_64__
  unsigned a, b, c, d;
  switch (g) {
  case Gate::X87:
    return __get_cpuid(1, &a, &b, &c, &d) && (d & 1);
  case Gate::Mmx:
    return __get_cpuid(1, &a, &b, &c, &d) && (d & (1u << 23));
  case Gate::Sse2:
    return __builtin_cpu_supports("sse2");
  case Gate::Avx:
    return __builtin_cpu_supports("avx");
  case Gate::Avx512:
    return __builtin_cpu_supports("avx512f");
  case Gate::Avx512bw:
    return __builtin_cpu_supports("avx512f") &&
           __builtin_cpu_supports("avx512bw");
  case Gate::Avx512vl:
    return __builtin_cpu_supports("avx512f") &&
           __builtin_cpu_supports("avx512vl");
  default:
    return false;
  }
#else
  if (g == Gate::Neon)
    return ic_simd::has_neon();
#if defined(__linux__) && defined(HWCAP_SVE)
  return g == Gate::Sve && (getauxval(AT_HWCAP) & HWCAP_SVE);
#else
  return false;
#endif
#endif
}
unsigned char run(size_t i) {
  const auto &t = cases[i];
  if (!available(t.gate) || !t.run)
    return 13;
  size_t n = 32, stride = 16, bytes = 16;
  switch (t.bank) {
  case Bank::B:
    bytes = 1;
    break;
  case Bank::H:
    bytes = 2;
    break;
  case Bank::S:
    bytes = 4;
    break;
  case Bank::D:
    bytes = 8;
    break;
  case Bank::Xmm:
    n = 16;
    break;
  case Bank::Ymm:
    n = 16;
    stride = bytes = 32;
    break;
  case Bank::Legacy:
  case Bank::Vex:
    n = 16;
    stride = 32;
    break;
  case Bank::Zmm:
    stride = bytes = 64;
    break;
  case Bank::Evex128:
    stride = 64;
    break;
  case Bank::Evex256:
    stride = 64;
    bytes = 32;
    break;
  case Bank::Mask:
    n = 8;
    stride = bytes = 2;
    break;
  case Bank::X87:
    n = 8;
    stride = bytes = 10;
    break;
  case Bank::Mask64:
  case Bank::Mmx:
    n = 8;
    stride = bytes = 8;
    break;
  case Bank::Z:
  case Bank::P:
  case Bank::Ffr: {
#if defined(__linux__) && defined(__aarch64__)
    const int config = prctl(PR_SVE_GET_VL);
    if (config < 0)
      return 14;
    size_t vl = config & PR_SVE_VL_LEN_MASK;
    if (vl < 16 || vl > 256 || vl % 16)
      return 10;
    n = t.bank == Bank::Z ? 32 : t.bank == Bank::P ? 16 : 1;
    stride = bytes = t.bank == Bank::Z ? vl : vl / 8;
    break;
#else
    return 13;
#endif
  }
  default:
    break;
  }
  alignas(64) unsigned char in[32 * 256], out[sizeof in], expected[sizeof in];
  for (int seed : {0x57, 0xa8}) {
    for (size_t r = 0; r < n; ++r) {
      for (size_t j = 0; j < stride; ++j)
        in[r * stride + j] =
            static_cast<unsigned char>((r * 61 + j * 19) ^ seed);
      if (t.bank == Bank::X87) {
        // Explicit integer bit, finite exponent, and low fraction bits
        // that a conversion through binary64 would lose.
        in[r * stride + 7] |= 0x80;
        in[r * stride + 8] = 0xf8 + r;
        in[r * stride + 9] = seed == 0x57 ? 0x3f : 0xbf;
      }
    }
    // WRFFR accepts a monotonic predicate, with active bits at the low end.
    if (t.bank == Bank::Ffr)
      for (size_t j = 0; j < stride; ++j)
        in[j] = j < (seed == 0x57 ? stride / 2 : stride) ? 255 : 0;
    const size_t size = n * stride + (t.store ? 48 : 0);
    std::memcpy(expected, in, n * stride);
    auto dest = expected + t.index * stride;
    if (t.store) {
      std::fill(expected + 512, expected + size, 0x5a);
      std::memcpy(expected + 528, in + t.index * stride, bytes);
    } else if (t.bank == Bank::Not) {
      for (size_t j = 0; j < bytes; ++j)
        dest[j] ^= 0xff;
    } else if (t.bank == Bank::X87) {
      if (t.index)
        for (size_t j = 0; j < bytes; ++j)
          std::swap(expected[j], dest[j]);
    } else {
      std::memcpy(dest, in + ((t.index + 1) % n) * stride, bytes);
      if (t.bank != Bank::Legacy)
        std::fill(dest + bytes, dest + stride, 0);
    }
    for (size_t j = 0; j < size; ++j)
      out[j] = ~expected[j];
    if (t.store) {
      std::fill(out + 512, out + size, 0x5a);
      for (size_t j = 0; j < bytes; ++j)
        out[528 + j] = ~expected[528 + j];
    }
    t.run(in, out);
    for (size_t j = 0; j < size; ++j)
      if (out[j] != expected[j]) {
        std::fprintf(stderr,
                     "slot=%zu byte=%zu expected=%02x actual=%02x stride=%zu",
                     j / stride, j % stride, expected[j], out[j], stride);
        return 10;
      }
  }
  return 0;
}
} // namespace vreg
EXPORT_SUITE(vreg);
