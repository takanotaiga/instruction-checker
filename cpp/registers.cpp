#include "registry.hpp"
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <cstddef>

namespace registers {
using std::size_t;
struct State {
  uint64_t before[33], after[33];
};
static_assert(offsetof(State, after) == 264);
#include "reg_decl.inc"
enum class Op {
  Copy,
  Invert,
  ReadHigh,
  WriteHigh,
  InvertHigh,
  Zero,
  Discard,
  Adjust
};
struct Case {
  const char *name;
  void (*probe)(State *);
  unsigned src, dst, width;
  Op op;
};
constexpr Case tests[] = {
#include "reg_cases.inc"
};
size_t count() { return std::size(tests); }
const char *name(size_t i) { return tests[i].name; }
unsigned char run(size_t i) {
  const auto &t = tests[i];
#ifdef __aarch64__
  constexpr unsigned n = 32;
#else
  constexpr unsigned n = 16;
#endif
  for (uint64_t seed : {0x8394de567f12a369ULL, 0x7c6b21a980ed5c96ULL}) {
    State s{};
    for (unsigned r = 0; r < n; ++r)
      s.before[r] = seed ^ (0x193b792ec459d113ULL * r);
    s.before[32] = 0xa0000000;
    t.probe(&s);
    auto expected = s.before;
    uint64_t v = expected[t.src];
    uint64_t mask = t.width == 64 ? UINT64_MAX : (uint64_t{1} << t.width) - 1;
    if (t.op == Op::Zero)
      v = 0;
    if (t.op == Op::Adjust)
      v += 16;
    if (t.op == Op::Invert || t.op == Op::InvertHigh)
      v = ~v;
    if (t.op == Op::ReadHigh)
      v >>= 8;
    if (t.op == Op::WriteHigh) {
      v <<= 8;
      mask <<= 8;
    }
    if (t.op == Op::InvertHigh)
      mask <<= 8;
    if (t.op != Op::Discard)
      expected[t.dst] =
          (v & mask) | (t.width >= 32 ? 0 : expected[t.dst] & ~mask);
    for (unsigned r = 0; r <= 32; ++r) {
      if (r >= n && r != 32)
        continue;
#if defined(__APPLE__) && defined(__aarch64__)
      if (r == 18)
        continue;
#endif
      // On x86 compare arithmetic status flags, not system-maintained bits.
      const uint64_t valid = (n == 16 && r == 32) ? 0x8d5ULL : UINT64_MAX;
      if ((expected[r] ^ s.after[r]) & valid) {
        std::fprintf(stderr, "slot=%u expected=%016llx actual=%016llx", r,
                     (unsigned long long)expected[r],
                     (unsigned long long)s.after[r]);
        return 10;
      }
    }
  }
  return 0;
}
} // namespace registers
EXPORT_SUITE(registers);
