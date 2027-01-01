#pragma once
namespace arm_flags {
enum class Producer { adds, subs, ands };
enum class Select { csel, csinc, csinv, csneg };
enum class Cond { hi, ls, gt, le, eq, vs, cs, mi };
using State = std::array<uint64_t, 6>;
using Sequence = void (*)(uint64_t, uint64_t, uint64_t *);

// x9 is both the first operand and result. x11 is simultaneously the first
// selection operand and destination. With W operands both upper halves start
// nonzero. Store full X registers so incorrect zero-extension is observable.
// The EOR pair does real work without updating NZCV. No instruction between
// the producer and MRS is allowed to change the flags.
#define IC_ASM_BODY(op, sel, cc, prefix, lhs, rhs, yes, no)                    \
  asm volatile("mov x13, #0xf0000000\n\tmsr nzcv, x13\n\t"                     \
               "mov x9, %x0\n\t"                                               \
               "mov x10, %x1\n\t"                                              \
               "mov x11, #13\n\t"                                              \
               "mov x12, #5\n\t" prefix #op " " lhs ", " lhs ", " rhs "\n\t"   \
               "eor x17, x11, x12\n\t"                                         \
               "eor x12, x17, x11\n\t" #sel " " yes ", " yes ", " no ", " #cc  \
               "\n\t"                                                          \
               "adc x13, x11, xzr\n\t"                                         \
               "sbc x14, x12, xzr\n\t"                                         \
               "mov x15, #1\n\t"                                               \
               "b." #cc " 1f\n\t"                                              \
               "mov x15, #0\n\t"                                               \
               "1: mrs x16, nzcv\n\t"                                          \
               "lsr x16, x16, #28\n\t"                                         \
               "stp x9, x11, [%2]\n\t"                                         \
               "stp x13, x14, [%2,#16]\n\t"                                    \
               "stp x15, x16, [%2,#32]"                                        \
               :                                                               \
               : "r"(a), "r"(b), "r"(out)                                      \
               : "x9", "x10", "x11", "x12", "x13", "x14", "x15", "x16", "x17", \
                 "cc", "memory")
#define IC_UPPER_ONES                                                          \
  "orr x9, x9, #0xffffffff00000000\n\torr x11, x11, #0xffffffff00000000\n\t"
#define IC_SEQUENCE(op, sel, cc)                                               \
  [[gnu::noinline]] static void op##_##sel##_##cc##_u32(                       \
      uint64_t a, uint64_t b, uint64_t *out) {                                 \
    IC_ASM_BODY(op, sel, cc, IC_UPPER_ONES, "w9", "w10", "w11", "w12");        \
  }                                                                            \
  [[gnu::noinline]] static void op##_##sel##_##cc##_u64(                       \
      uint64_t a, uint64_t b, uint64_t *out) {                                 \
    IC_ASM_BODY(op, sel, cc, "", "x9", "x10", "x11", "x12");                   \
  }
#define IC_ALL_SEQUENCES(X, op)                                                \
  X(op, csel, hi)                                                              \
  X(op, csel, gt)                                                              \
  X(op, csinc, ls) X(op, csinc, le) X(op, csinv, eq) X(op, csinv, vs)          \
      X(op, csneg, cs) X(op, csneg, mi)
IC_ALL_SEQUENCES(IC_SEQUENCE, adds)
IC_ALL_SEQUENCES(IC_SEQUENCE, subs)
IC_ALL_SEQUENCES(IC_SEQUENCE, ands)
#undef IC_SEQUENCE
#undef IC_UPPER_ONES
#undef IC_ASM_BODY

// Independent unsigned arithmetic avoids signed overflow for both widths.
static State reference(Producer producer, Select select, Cond cond,
                       unsigned bits, uint64_t a, uint64_t b) {
  const uint64_t mask = bits == 32 ? UINT32_MAX : UINT64_MAX;
  const uint64_t sign = uint64_t{1} << (bits - 1);
  uint64_t result = 0;
  bool c = false, v = false;
  switch (producer) {
  case Producer::adds:
    result = (a + b) & mask;
    c = result < a;
    v = (~(a ^ b) & (result ^ a) & sign) != 0;
    break;
  case Producer::subs:
    result = (a - b) & mask;
    c = a >= b;
    v = ((a ^ b) & (result ^ a) & sign) != 0;
    break;
  case Producer::ands:
    result = a & b;
    break;
  }
  const bool n = (result & sign) != 0, z = result == 0;
  bool take = false;
  switch (cond) {
  case Cond::hi:
    take = c && !z;
    break;
  case Cond::ls:
    take = !c || z;
    break;
  case Cond::gt:
    take = !z && (n == v);
    break;
  case Cond::le:
    take = z || (n != v);
    break;
  case Cond::eq:
    take = z;
    break;
  case Cond::vs:
    take = v;
    break;
  case Cond::cs:
    take = c;
    break;
  case Cond::mi:
    take = n;
    break;
  }
  uint64_t chosen = 13;
  if (!take) {
    switch (select) {
    case Select::csel:
      chosen = 5;
      break;
    case Select::csinc:
      chosen = 6;
      break;
    case Select::csinv:
      chosen = mask - 5;
      break;
    case Select::csneg:
      chosen = mask - 4;
      break;
    }
  }
  const auto nzcv = uint64_t((n << 3) | (z << 2) | (c << 1) | v);
  return {result,          chosen,         chosen + uint64_t(c),
          4 + uint64_t(c), uint64_t(take), nzcv};
}

enum class Vector {
  zero,
  wrap,
  carry,
  overflow,
  high,
  borrow,
  both_negative,
  positive
};
static bool check(Sequence sequence, Producer producer, Select select,
                  Cond cond, unsigned bits, Vector input) {
  const uint64_t mask = bits == 32 ? UINT32_MAX : UINT64_MAX;
  const uint64_t sign = uint64_t{1} << (bits - 1);
  uint64_t a = 0, b = 0;
  switch (input) {
  case Vector::zero:
    break;
  case Vector::wrap:
    a = mask;
    b = 1;
    break;
  case Vector::carry:
    a = mask;
    b = 2;
    break;
  case Vector::overflow:
    a = sign - 1;
    b = 1;
    break;
  case Vector::high:
    a = sign;
    b = 1;
    break;
  case Vector::borrow:
    a = 1;
    b = mask;
    break;
  case Vector::both_negative:
    a = sign;
    b = sign;
    break;
  case Vector::positive:
    a = 13;
    b = 5;
    break;
  }
  const State expected = reference(producer, select, cond, bits, a, b);
  State first{};
  constexpr const char *fields[]{"result", "selected", "adc",
                                 "sbc",    "branch",   "nzcv"};
  for (unsigned iteration = 0; iteration <= 2048; ++iteration) {
    State actual{};
    sequence(a, b, actual.data());
    if (iteration == 0)
      first = actual;
    for (size_t i = 0; i < actual.size(); ++i)
      if (actual[i] != expected[i] || actual[i] != first[i]) {
        std::fprintf(
            stderr,
            "iteration=%u width=%u a=0x%llx b=0x%llx %s expected=0x%llx "
            "first=0x%llx actual=0x%llx\n",
            iteration, bits, (unsigned long long)a, (unsigned long long)b,
            fields[i], (unsigned long long)expected[i],
            (unsigned long long)first[i], (unsigned long long)actual[i]);
        return false;
      }
  }
  return true;
}
} // namespace arm_flags
