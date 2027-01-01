#pragma once

namespace x86_bits {
enum class Op {
  bextr,
  tzcnt,
  shlx,
  shrx,
  sarx,
  pext,
  pdep,
  lzcnt,
  popcnt,
  movbe_load,
  movbe_store
};

// Use the guest-visible CPUID bits. Without the respective bit, TZCNT and
// LZCNT can decode as BSF and BSR and silently produce a different result.
inline bool available(Op op) {
  unsigned a{}, b{}, c{}, d{};
  switch (op) {
  case Op::lzcnt:
    return __get_cpuid_count(0x80000001u, 0, &a, &b, &c, &d) && (c & (1u << 5));
  case Op::popcnt:
    return __get_cpuid_count(1, 0, &a, &b, &c, &d) && (c & (1u << 23));
  case Op::movbe_load:
  case Op::movbe_store:
    return __get_cpuid_count(1, 0, &a, &b, &c, &d) && (c & (1u << 22));
  case Op::bextr:
  case Op::tzcnt:
    return __get_cpuid_count(7, 0, &a, &b, &c, &d) && (b & (1u << 3));
  default:
    return __get_cpuid_count(7, 0, &a, &b, &c, &d) && (b & (1u << 8));
  }
}

// Explicit register operands force the width even at -O0. The memory
// operands distinguish the load and store forms of MOVBE.
template <Op op, class U> __attribute__((noinline)) U execute(U x, U control) {
  U result;
#define BIT_BINARY(id)                                                         \
  if constexpr (op == Op::id)                                                  \
    asm volatile(#id " %2, %1, %0"                                             \
                 : "=r"(result)                                                \
                 : "r"(x), "r"(control)                                        \
                 : "cc");
#define BIT_UNARY(id)                                                          \
  if constexpr (op == Op::id)                                                  \
    asm volatile(#id " %1, %0" : "=r"(result) : "r"(x) : "cc");
  BIT_BINARY(bextr)
  BIT_BINARY(shlx)
  BIT_BINARY(shrx)
  BIT_BINARY(sarx)
  BIT_BINARY(pext)
  BIT_BINARY(pdep)
  BIT_UNARY(tzcnt)
  BIT_UNARY(lzcnt)
  BIT_UNARY(popcnt)
#undef BIT_UNARY
#undef BIT_BINARY
  if constexpr (op == Op::movbe_load)
    asm volatile("movbe %1, %0" : "=r"(result) : "m"(x));
  if constexpr (op == Op::movbe_store)
    asm volatile("movbe %1, %0" : "=m"(result) : "r"(x));
  return result;
}

template <class U> constexpr unsigned width = std::numeric_limits<U>::digits;
template <class U> constexpr U high = U(1) << (width<U> - 1);
template <class U> constexpr U alternate = U(0xaaaaaaaaaaaaaaaaULL);
template <class U> constexpr U sparse = high<U> | U(0x10081);

template <class U> U reference(Op op, U x, U control) {
  constexpr auto n = width<U>;
  const unsigned shift = unsigned(control & (n - 1));
  U out = 0;
  switch (op) {
  case Op::tzcnt:
    while (out < n && ((x >> out) & 1) == 0)
      ++out;
    break;
  case Op::lzcnt:
    while (out < n && ((x >> (n - 1 - out)) & 1) == 0)
      ++out;
    break;
  case Op::popcnt:
    for (unsigned i = 0; i < n; ++i)
      out += (x >> i) & 1;
    break;
  case Op::shlx:
    return x << shift;
  case Op::shrx:
    return x >> shift;
  case Op::sarx:
    // Fill shifted-in bits explicitly. Do not shift by n when shift == 0.
    out = x >> shift;
    if (shift && (x & high<U>))
      out |= ~U(0) << (n - shift);
    break;
  case Op::bextr: {
    unsigned start = control & 0xff, length = (control >> 8) & 0xff;
    for (unsigned i = 0; i < length && start + i < n; ++i)
      out |= ((x >> (start + i)) & 1) << i;
    break;
  }
  case Op::pext:
  case Op::pdep: {
    unsigned packed = 0;
    for (unsigned pos = 0; pos < n; ++pos) {
      if (!(control & (U(1) << pos)))
        continue;
      if (op == Op::pext)
        out |= ((x >> pos) & 1) << packed;
      else
        out |= ((x >> packed) & 1) << pos;
      ++packed;
    }
    break;
  }
  case Op::movbe_load:
  case Op::movbe_store:
    for (unsigned i = 0; i < n; i += 8)
      out |= ((x >> i) & 0xff) << (n - i - 8);
    break;
  }
  return out;
}

template <Op op, class U> bool check(U x, U control = 0) {
  volatile U input = x, arg = control;
  const U expected = reference(op, x, control);
  const U observed = execute<op, U>(input, arg);
  if (expected == observed)
    return true;
  std::fprintf(stderr,
               "value=0x%llx control=0x%llx expected=0x%llx actual=0x%llx\n",
               static_cast<unsigned long long>(x),
               static_cast<unsigned long long>(control),
               static_cast<unsigned long long>(expected),
               static_cast<unsigned long long>(observed));
  return false;
}
} // namespace x86_bits
