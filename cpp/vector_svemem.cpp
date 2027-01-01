#include "registry.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#if defined(__aarch64__) && defined(__linux__)
#include <sys/auxv.h>
#endif

namespace vector_svemem {
using std::size_t;
#ifdef __aarch64__
namespace {
enum class Gate { Sve, Sve2, Sve2p1, F64mm };
enum class Mode { Read, Write, Prefetch };
bool available(Gate g) {
#if defined(__linux__)
  // Linux arm64 UAPI HWCAP_SVE and HWCAP2_{SVE2,SVE2P1,SVEF64MM}.
  if (!(getauxval(AT_HWCAP) & (1UL << 22)))
    return false;
  const auto cap = getauxval(AT_HWCAP2);
  switch (g) {
  case Gate::Sve:
    return true;
  case Gate::Sve2:
    return cap & (1UL << 1);
  case Gate::Sve2p1:
    return cap & (1UL << 36);
  case Gate::F64mm:
    return cap & (1UL << 11);
  }
#else
  (void)g;
#endif
  return false;
}
using Buffer = std::array<unsigned char, 4 * 256>;
struct alignas(64) Bank {
  Buffer memory;
  Buffer regs;
  std::uint64_t offsets[32]{};
};
struct Test {
  const char *id;
  Gate gate;
  Mode mode;
  unsigned bytes, lane, streams, repeat;
  bool inactive;
  void (*execute)(Bank &);
};
__attribute__((noinline)) size_t vector_bytes() {
  size_t bytes;
  asm volatile(".inst 0x0420e3e9\n\tmov %0,x9" : "=r"(bytes)::"x9");
  return bytes;
}
// Issue an instruction with the specified predicate. Word encodings avoid
// dependence on SVE assembler extensions in the SDK. The per-case comment
// gives the exact assembly used to generate that word. Preserve caller FFR.
// P0/P1, Z0..Z4 are caller-saved under the base AArch64 PCS.
#define CODE(word, predicate)                                                  \
  +[](Bank &bank) {                                                            \
    asm volatile(                                                              \
        "mov x9,%0\n\tmov x10,%1\n\tmov x11,%2\n\t"                            \
        ".inst 0x2519f001\n\t.inst 0x252c9000\n\t.inst " #predicate "\n\t"     \
        ".inst 0x85804140\n\t.inst 0x85804541\n\t.inst 0x85804942\n\t.inst "   \
        "0x85804d43\n\t.inst 0x85804164\n\t"                                   \
        ".inst " #word "\n\t"                                                  \
        ".inst 0xe5804140\n\t.inst 0xe5804541\n\t.inst 0xe5804942\n\t.inst "   \
        "0xe5804d43\n\t.inst 0x25289020" ::"r"(bank.memory.data()),            \
        "r"(bank.regs.data()), "r"(bank.offsets)                               \
        : "memory", "x9", "x10", "x11", "v0", "v1", "v2", "v3", "v4");         \
  }
#define TEST(name, gate, mode, bytes, lane, streams, repeat, word)             \
  {"simd.arm64.sve." #name ".memory.all_active",                               \
   Gate::gate,                                                                 \
   Mode::mode,                                                                 \
   bytes,                                                                      \
   lane,                                                                       \
   streams,                                                                    \
   repeat,                                                                     \
   false,                                                                      \
   CODE(word, 0x2518e3e0)},                                                    \
      {"simd.arm64.sve." #name ".memory.none_active",                          \
       Gate::gate,                                                             \
       Mode::mode,                                                             \
       bytes,                                                                  \
       lane,                                                                   \
       streams,                                                                \
       repeat,                                                                 \
       true,                                                                   \
       CODE(word, 0x2518e400)},
#define RAW(name, gate, mode, bytes, lane, streams, repeat, word)              \
  {"simd.arm64.sve." #name ".memory.full_vector",                              \
   Gate::gate,                                                                 \
   Mode::mode,                                                                 \
   bytes,                                                                      \
   lane,                                                                       \
   streams,                                                                    \
   repeat,                                                                     \
   false,                                                                      \
   CODE(word, 0x2518e3e0)},
// clang-format off
const Test cases[]={
  TEST(ld1b, Sve, Read, 1, 1, 1, 0, 0xa400a120) // ld1b {z0.b}, p0/z, [x9]
  TEST(ld1d, Sve, Read, 8, 8, 1, 0, 0xa5e0a120) // ld1d {z0.d}, p0/z, [x9]
  TEST(ld1h, Sve, Read, 2, 2, 1, 0, 0xa4a0a120) // ld1h {z0.h}, p0/z, [x9]
  TEST(ld1q, Sve2p1, Read, 16, 16, 1, 0, 0xc409a080) // ld1q {z0.q}, p0/z, [z4.d, x9]
  TEST(ld1rb, Sve, Read, 1, 1, 1, 1, 0x84408120) // ld1rb {z0.b}, p0/z, [x9]
  TEST(ld1rd, Sve, Read, 8, 8, 1, 8, 0x85c0e120) // ld1rd {z0.d}, p0/z, [x9]
  TEST(ld1rh, Sve, Read, 2, 2, 1, 2, 0x84c0a120) // ld1rh {z0.h}, p0/z, [x9]
  TEST(ld1rob, F64mm, Read, 1, 1, 1, 32, 0xa4202120) // ld1rob {z0.b}, p0/z, [x9]
  TEST(ld1rod, F64mm, Read, 8, 8, 1, 32, 0xa5a02120) // ld1rod {z0.d}, p0/z, [x9]
  TEST(ld1roh, F64mm, Read, 2, 2, 1, 32, 0xa4a02120) // ld1roh {z0.h}, p0/z, [x9]
  TEST(ld1row, F64mm, Read, 4, 4, 1, 32, 0xa5202120) // ld1row {z0.s}, p0/z, [x9]
  TEST(ld1rqb, Sve, Read, 1, 1, 1, 16, 0xa4002120) // ld1rqb {z0.b}, p0/z, [x9]
  TEST(ld1rqd, Sve, Read, 8, 8, 1, 16, 0xa5802120) // ld1rqd {z0.d}, p0/z, [x9]
  TEST(ld1rqh, Sve, Read, 2, 2, 1, 16, 0xa4802120) // ld1rqh {z0.h}, p0/z, [x9]
  TEST(ld1rqw, Sve, Read, 4, 4, 1, 16, 0xa5002120) // ld1rqw {z0.s}, p0/z, [x9]
  TEST(ld1rsb, Sve, Read, 1, 8, 1, 1, 0x85c08120) // ld1rsb {z0.d}, p0/z, [x9]
  TEST(ld1rsh, Sve, Read, 2, 8, 1, 2, 0x85408120) // ld1rsh {z0.d}, p0/z, [x9]
  TEST(ld1rsw, Sve, Read, 4, 8, 1, 4, 0x84c08120) // ld1rsw {z0.d}, p0/z, [x9]
  TEST(ld1rw, Sve, Read, 4, 4, 1, 4, 0x8540c120) // ld1rw {z0.s}, p0/z, [x9]
  TEST(ld1sb, Sve, Read, 1, 8, 1, 0, 0xa580a120) // ld1sb {z0.d}, p0/z, [x9]
  TEST(ld1sh, Sve, Read, 2, 8, 1, 0, 0xa500a120) // ld1sh {z0.d}, p0/z, [x9]
  TEST(ld1sw, Sve, Read, 4, 8, 1, 0, 0xa480a120) // ld1sw {z0.d}, p0/z, [x9]
  TEST(ld1w, Sve, Read, 4, 4, 1, 0, 0xa540a120) // ld1w {z0.s}, p0/z, [x9]
  TEST(ld2b, Sve, Read, 1, 1, 2, 0, 0xa420e120) // ld2b {z0.b, z1.b}, p0/z, [x9]
  TEST(ld2d, Sve, Read, 8, 8, 2, 0, 0xa5a0e120) // ld2d {z0.d, z1.d}, p0/z, [x9]
  TEST(ld2h, Sve, Read, 2, 2, 2, 0, 0xa4a0e120) // ld2h {z0.h, z1.h}, p0/z, [x9]
  TEST(ld2q, Sve2p1, Read, 16, 16, 2, 0, 0xa490e120) // ld2q {z0.q, z1.q}, p0/z, [x9]
  TEST(ld2w, Sve, Read, 4, 4, 2, 0, 0xa520e120) // ld2w {z0.s, z1.s}, p0/z, [x9]
  TEST(ld3b, Sve, Read, 1, 1, 3, 0, 0xa440e120) // ld3b {z0.b, z1.b, z2.b}, p0/z, [x9]
  TEST(ld3d, Sve, Read, 8, 8, 3, 0, 0xa5c0e120) // ld3d {z0.d, z1.d, z2.d}, p0/z, [x9]
  TEST(ld3h, Sve, Read, 2, 2, 3, 0, 0xa4c0e120) // ld3h {z0.h, z1.h, z2.h}, p0/z, [x9]
  TEST(ld3q, Sve2p1, Read, 16, 16, 3, 0, 0xa510e120) // ld3q {z0.q, z1.q, z2.q}, p0/z, [x9]
  TEST(ld3w, Sve, Read, 4, 4, 3, 0, 0xa540e120) // ld3w {z0.s, z1.s, z2.s}, p0/z, [x9]
  TEST(ld4b, Sve, Read, 1, 1, 4, 0, 0xa460e120) // ld4b {z0.b, z1.b, z2.b, z3.b}, p0/z, [x9]
  TEST(ld4d, Sve, Read, 8, 8, 4, 0, 0xa5e0e120) // ld4d {z0.d, z1.d, z2.d, z3.d}, p0/z, [x9]
  TEST(ld4h, Sve, Read, 2, 2, 4, 0, 0xa4e0e120) // ld4h {z0.h, z1.h, z2.h, z3.h}, p0/z, [x9]
  TEST(ld4q, Sve2p1, Read, 16, 16, 4, 0, 0xa590e120) // ld4q {z0.q, z1.q, z2.q, z3.q}, p0/z, [x9]
  TEST(ld4w, Sve, Read, 4, 4, 4, 0, 0xa560e120) // ld4w {z0.s, z1.s, z2.s, z3.s}, p0/z, [x9]
  TEST(ldff1b, Sve, Read, 1, 1, 1, 0, 0xa41f6120) // ldff1b {z0.b}, p0/z, [x9]
  TEST(ldff1d, Sve, Read, 8, 8, 1, 0, 0xa5ff6120) // ldff1d {z0.d}, p0/z, [x9]
  TEST(ldff1h, Sve, Read, 2, 2, 1, 0, 0xa4bf6120) // ldff1h {z0.h}, p0/z, [x9]
  TEST(ldff1sb, Sve, Read, 1, 8, 1, 0, 0xa59f6120) // ldff1sb {z0.d}, p0/z, [x9]
  TEST(ldff1sh, Sve, Read, 2, 8, 1, 0, 0xa51f6120) // ldff1sh {z0.d}, p0/z, [x9]
  TEST(ldff1sw, Sve, Read, 4, 8, 1, 0, 0xa49f6120) // ldff1sw {z0.d}, p0/z, [x9]
  TEST(ldff1w, Sve, Read, 4, 4, 1, 0, 0xa55f6120) // ldff1w {z0.s}, p0/z, [x9]
  TEST(ldnf1b, Sve, Read, 1, 1, 1, 0, 0xa410a120) // ldnf1b {z0.b}, p0/z, [x9]
  TEST(ldnf1d, Sve, Read, 8, 8, 1, 0, 0xa5f0a120) // ldnf1d {z0.d}, p0/z, [x9]
  TEST(ldnf1h, Sve, Read, 2, 2, 1, 0, 0xa4b0a120) // ldnf1h {z0.h}, p0/z, [x9]
  TEST(ldnf1sb, Sve, Read, 1, 8, 1, 0, 0xa590a120) // ldnf1sb {z0.d}, p0/z, [x9]
  TEST(ldnf1sh, Sve, Read, 2, 8, 1, 0, 0xa510a120) // ldnf1sh {z0.d}, p0/z, [x9]
  TEST(ldnf1sw, Sve, Read, 4, 8, 1, 0, 0xa490a120) // ldnf1sw {z0.d}, p0/z, [x9]
  TEST(ldnf1w, Sve, Read, 4, 4, 1, 0, 0xa550a120) // ldnf1w {z0.s}, p0/z, [x9]
  TEST(ldnt1b, Sve, Read, 1, 1, 1, 0, 0xa400e120) // ldnt1b {z0.b}, p0/z, [x9]
  TEST(ldnt1d, Sve, Read, 8, 8, 1, 0, 0xa580e120) // ldnt1d {z0.d}, p0/z, [x9]
  TEST(ldnt1h, Sve, Read, 2, 2, 1, 0, 0xa480e120) // ldnt1h {z0.h}, p0/z, [x9]
  TEST(ldnt1sb, Sve2, Read, 1, 8, 1, 0, 0xc4098080) // ldnt1sb {z0.d}, p0/z, [z4.d, x9]
  TEST(ldnt1sh, Sve2, Read, 2, 8, 1, 0, 0xc4898080) // ldnt1sh {z0.d}, p0/z, [z4.d, x9]
  TEST(ldnt1sw, Sve2, Read, 4, 8, 1, 0, 0xc5098080) // ldnt1sw {z0.d}, p0/z, [z4.d, x9]
  TEST(ldnt1w, Sve, Read, 4, 4, 1, 0, 0xa500e120) // ldnt1w {z0.s}, p0/z, [x9]
  RAW(ldr, Sve, Read, 1, 1, 1, 0, 0x85804120) // ldr z0, [x9]
  TEST(prfb, Sve, Prefetch, 1, 1, 1, 0, 0x85c00120) // prfb pldl1keep, p0, [x9]
  TEST(prfd, Sve, Prefetch, 8, 8, 1, 0, 0x85c06120) // prfd pldl1keep, p0, [x9]
  TEST(prfh, Sve, Prefetch, 2, 2, 1, 0, 0x85c02120) // prfh pldl1keep, p0, [x9]
  TEST(prfw, Sve, Prefetch, 4, 4, 1, 0, 0x85c04120) // prfw pldl1keep, p0, [x9]
  TEST(st1b, Sve, Write, 1, 1, 1, 0, 0xe400e120) // st1b {z0.b}, p0, [x9]
  TEST(st1d, Sve, Write, 8, 8, 1, 0, 0xe5e0e120) // st1d {z0.d}, p0, [x9]
  TEST(st1h, Sve, Write, 2, 2, 1, 0, 0xe4a0e120) // st1h {z0.h}, p0, [x9]
  TEST(st1q, Sve2p1, Write, 16, 16, 1, 0, 0xe4292080) // st1q {z0.q}, p0, [z4.d, x9]
  TEST(st1w, Sve, Write, 4, 4, 1, 0, 0xe540e120) // st1w {z0.s}, p0, [x9]
  TEST(st2b, Sve, Write, 1, 1, 2, 0, 0xe430e120) // st2b {z0.b, z1.b}, p0, [x9]
  TEST(st2d, Sve, Write, 8, 8, 2, 0, 0xe5b0e120) // st2d {z0.d, z1.d}, p0, [x9]
  TEST(st2h, Sve, Write, 2, 2, 2, 0, 0xe4b0e120) // st2h {z0.h, z1.h}, p0, [x9]
  TEST(st2q, Sve2p1, Write, 16, 16, 2, 0, 0xe4400120) // st2q {z0.q, z1.q}, p0, [x9]
  TEST(st2w, Sve, Write, 4, 4, 2, 0, 0xe530e120) // st2w {z0.s, z1.s}, p0, [x9]
  TEST(st3b, Sve, Write, 1, 1, 3, 0, 0xe450e120) // st3b {z0.b, z1.b, z2.b}, p0, [x9]
  TEST(st3d, Sve, Write, 8, 8, 3, 0, 0xe5d0e120) // st3d {z0.d, z1.d, z2.d}, p0, [x9]
  TEST(st3h, Sve, Write, 2, 2, 3, 0, 0xe4d0e120) // st3h {z0.h, z1.h, z2.h}, p0, [x9]
  TEST(st3q, Sve2p1, Write, 16, 16, 3, 0, 0xe4800120) // st3q {z0.q, z1.q, z2.q}, p0, [x9]
  TEST(st3w, Sve, Write, 4, 4, 3, 0, 0xe550e120) // st3w {z0.s, z1.s, z2.s}, p0, [x9]
  TEST(st4b, Sve, Write, 1, 1, 4, 0, 0xe470e120) // st4b {z0.b, z1.b, z2.b, z3.b}, p0, [x9]
  TEST(st4d, Sve, Write, 8, 8, 4, 0, 0xe5f0e120) // st4d {z0.d, z1.d, z2.d, z3.d}, p0, [x9]
  TEST(st4h, Sve, Write, 2, 2, 4, 0, 0xe4f0e120) // st4h {z0.h, z1.h, z2.h, z3.h}, p0, [x9]
  TEST(st4q, Sve2p1, Write, 16, 16, 4, 0, 0xe4c00120) // st4q {z0.q, z1.q, z2.q, z3.q}, p0, [x9]
  TEST(st4w, Sve, Write, 4, 4, 4, 0, 0xe570e120) // st4w {z0.s, z1.s, z2.s, z3.s}, p0, [x9]
  TEST(stnt1b, Sve, Write, 1, 1, 1, 0, 0xe410e120) // stnt1b {z0.b}, p0, [x9]
  TEST(stnt1d, Sve, Write, 8, 8, 1, 0, 0xe590e120) // stnt1d {z0.d}, p0, [x9]
  TEST(stnt1h, Sve, Write, 2, 2, 1, 0, 0xe490e120) // stnt1h {z0.h}, p0, [x9]
  TEST(stnt1w, Sve, Write, 4, 4, 1, 0, 0xe510e120) // stnt1w {z0.s}, p0, [x9]
  RAW(str, Sve, Write, 1, 1, 1, 0, 0xe5804120) // str z0, [x9]
};
// clang-format on
#undef RAW
#undef TEST
#undef CODE

// Build the reference on bytes only. Structure loads deinterleave memory;
// stores reverse the mapping. The remaining bytes must stay unchanged.
void expected(Bank &bank, const Test &t, size_t vl) {
  if (t.mode == Mode::Prefetch)
    return;
  for (size_t r = 0; r < t.streams; ++r) {
    for (size_t j = 0; j < vl / t.lane; ++j) {
      size_t offset = (j * t.streams + r) * t.bytes;
      if (t.repeat)
        offset %= t.repeat;
      auto *mem = bank.memory.data() + offset;
      auto *reg = bank.regs.data() + r * vl + j * t.lane;
      if (t.mode == Mode::Write) {
        if (!t.inactive)
          std::memcpy(mem, reg, t.bytes);
      } else if (t.inactive)
        std::memset(reg, 0, t.lane);
      else {
        std::memcpy(reg, mem, t.bytes);
        if (t.lane > t.bytes)
          std::memset(reg + t.bytes, (mem[t.bytes - 1] & 0x80) ? 255 : 0,
                      t.lane - t.bytes);
      }
    }
  }
}
bool match(const char *id, const Buffer &observed, const Buffer &ref,
           size_t vl) {
  for (size_t i = 0; i < observed.size(); ++i)
    if (observed[i] != ref[i]) {
      std::fprintf(stderr, "%s[%zu] VL=%zu expected=0x%02x actual=0x%02x\n", id,
                   i, vl, unsigned(ref[i]), unsigned(observed[i]));
      return false;
    }
  return true;
}
} // namespace
size_t count() { return std::size(cases); }
const char *name(size_t i) { return i < count() ? cases[i].id : nullptr; }
unsigned char run(size_t i) {
  if (i >= count())
    return 2;
  const Test &t = cases[i];
  if (!available(t.gate))
    return 13;
  size_t vl = vector_bytes();
  if (!vl || vl > 256 || vl % 16 != 0)
    return 10;
  if (t.repeat > vl)
    return 14;
  // Keep the tested spans inside one page. First-fault and non-faulting
  // loads may legally stop early when a translation boundary intervenes.
  alignas(4096) Bank actual{};
  for (size_t n = 0; n < actual.memory.size(); ++n) {
    actual.memory[n] = static_cast<unsigned char>(17 + 59 * n + n / 256);
    actual.regs[n] = static_cast<unsigned char>(79 + 37 * n + n / 256);
  }
  // Q gather/scatter uses every second doubleword of the index vector.
  for (size_t n = 0; n < std::size(actual.offsets); ++n)
    actual.offsets[n] = n * (t.bytes == 16 ? 8 : t.bytes);
  auto ref = actual;
  expected(ref, t, vl);
  t.execute(actual);
  return match("Z0..3", actual.regs, ref.regs, vl) &&
                 match("memory", actual.memory, ref.memory, vl)
             ? 0
             : 10;
}
#else
size_t count() { return 0; }
const char *name(size_t) { return nullptr; }
unsigned char run(size_t) { return 2; }
#endif
} // namespace vector_svemem
EXPORT_SUITE(vector_svemem);
