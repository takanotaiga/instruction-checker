#include "registry.hpp"
#include <cstdint>
#include <bit>
#include <cstdio>
#include <cstring>
#include <iterator>
#if defined(__aarch64__) && defined(__linux__)
#include <sys/auxv.h>
#include <sys/prctl.h>
#endif
namespace vector_sve {
using std::size_t;
#ifdef __aarch64__
enum class Gate { sve, sve2, sve2p1, sve_aes2 };
static uint32_t float_bits(float f) { return std::bit_cast<uint32_t>(f); }
enum class Result { words, dwords, low, scalar, bytes };
struct Probe {
  const char *name;
  Gate gate;
  Result kind;
  uint64_t (*expected)(size_t, size_t);
  void (*execute)(unsigned char *);
};
// All probes use caller-saved Z0..Z3, P0..P3. Preserve the first-fault
// register through P7 and restore the FP environment even in batch mode.
#define SVE_TEST(op, kind, gate, expected, code)                                                             \
  {"simd.arm64.sve." #op "." #kind ".lanes", Gate::gate, Result::kind,                                       \
   +[]([[maybe_unused]] size_t vl, [[maybe_unused]] size_t i) -> uint64_t { return uint64_t(expected); },    \
   +[](unsigned char *out) {                                                                                 \
     asm volatile(                                                                                           \
         "mov x9,%0\n mrs x12,fpcr\n mrs x13,fpsr\n msr fpcr,xzr\n msr fpsr,xzr\n .inst 0x2519f007\n" code   \
         ".inst 0x252890e0\n msr fpcr,x12\n msr fpsr,x13" ::"r"(out)                                         \
         : "x9", "x10", "x11", "x12", "x13", "v0", "v1", "v2", "v3", "memory", "cc");                        \
   }},
const Probe cases[] = {
#include "vector_sve/generated.inc"
};
size_t count() { return std::size(cases); }
const char *name(size_t i) { return cases[i].name; }
unsigned char run(size_t index) {
#ifdef __linux__
  auto &t = cases[index];
  if (!(getauxval(AT_HWCAP) & (1ul << 22)))
    return 13;
  if (t.gate == Gate::sve2 && !(getauxval(AT_HWCAP2) & 2))
    return 13;
  if (t.gate == Gate::sve2p1 && !(getauxval(AT_HWCAP2) & (1ul << 36)))
    return 13;
  if (t.gate == Gate::sve_aes2 && !(getauxval(AT_HWCAP) & (1ul << 39)))
    return 13;
  int cfg = prctl(PR_SVE_GET_VL);
  if (cfg < 0)
    return 14;
  size_t vl = cfg & PR_SVE_VL_LEN_MASK;
  if (vl < 16 || vl > 256 || vl % 16)
    return 10;
  alignas(64) unsigned char out[256];
  std::memset(out, 0xa5, sizeof out);
  t.execute(out);
  size_t width = t.kind == Result::bytes ? 1 : t.kind == Result::dwords ? 8 : 4;
  size_t lanes = t.kind == Result::low || t.kind == Result::scalar ? 1 : vl / width;
  for (size_t i = 0; i < lanes; ++i) {
    uint64_t got = 0;
    std::memcpy(&got, out + i * width, width);
    uint64_t expected = t.expected(vl, i) & (UINT64_MAX >> (64 - 8 * width));
    if (got != expected) {
      std::fprintf(stderr, "VL=%zu lane=%zu got=%llx expected=%llx\n", vl, i, (unsigned long long)got,
                   (unsigned long long)expected);
      return 10;
    }
  }
  return 0;
#else
  (void)index;
  return 13;
#endif
}
#else
size_t count() { return 0; }
const char *name(size_t) { return nullptr; }
unsigned char run(size_t) { return 2; }
#endif
} // namespace vector_sve
EXPORT_SUITE(vector_sve);
