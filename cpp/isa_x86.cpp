#include "registry.hpp"
#include <cstdint>
#include <cstdio>
#if defined(__x86_64__)
#include <cpuid.h>
#include <bit>
#include <iterator>
#endif

namespace isa_x86 {
using std::size_t;
#if defined(__x86_64__)
namespace {
struct Test {
  const char *id;
  unsigned char (*execute)(unsigned);
  unsigned condition;
};
using U = uint64_t;
using Wide = __uint128_t;
using Signed = __int128_t;
constexpr U C = 1, P = 4, A = 16, Z = 64, S = 128, O = 2048, arithmetic = C | P | A | Z | S | O;
constexpr U logical = arithmetic & ~A;
constexpr U alternating = 0x95a539c3965ad297ull;
template <class T> constexpr unsigned width = sizeof(T) * 8;
template <class T> constexpr U mask = U(T(-1));
template <class T> constexpr U sign = U(1) << (width<T> - 1);

template <class T> Signed signed_value(U x) {
  return x & sign<T> ? Signed(x) - Signed(mask<T>) - 1 : Signed(x);
}
template <class T> U common_flags(U x) {
  unsigned byte = x & 255;
  bool even = (0x9669u >> ((byte ^ (byte >> 4)) & 15)) & 1;
  return (even ? P : 0) | (x == 0 ? Z : 0) | ((x & sign<T>) ? S : 0);
}
unsigned char verify(U got, U expected, U observed = 0, U wanted = 0, U defined = 0) {
  if (got == expected && ((observed ^ wanted) & defined) == 0)
    return 0;
  std::fprintf(stderr,
               "value=%016llx expected=%016llx flags=%03llx expected_flags=%03llx mask=%03llx",
               (unsigned long long)got, (unsigned long long)expected,
               (unsigned long long)(observed & defined), (unsigned long long)(wanted & defined),
               (unsigned long long)defined);
  return 10;
}
// Save flags without touching the SysV red zone. All memory arguments are
// consumed before changing RSP. LEA and POP preserve the tested flags.
#define SNAPSHOT " \n\tlea -128(%%rsp),%%rsp\n\tpushfq\n\tpopq %[flags]\n\tlea 128(%%rsp),%%rsp"
#define INITIAL "cmpl %[carry],%[carry]\n\tbt $0,%[carry]\n\t"
#define BASE "cmpl %%eax,%%eax\n\tstc\n\t"

enum class Op {
  add,
  adc,
  sub,
  sbb,
  cmp,
  and_,
  or_,
  xor_,
  test,
  inc,
  dec,
  neg,
  not_,
  mov,
  shl,
  shr,
  sar,
  rol,
  ror,
  rcl,
  rcr,
  shld,
  shrd,
  mul,
  imul,
  div_,
  idiv,
  bsf,
  bsr,
  bt,
  btc,
  btr,
  bts,
  xadd,
  xchg,
  cmpxchg,
  bswap,
  imul2,
  tzcnt,
  lzcnt,
  popcnt,
  andn,
  blsi,
  blsr,
  blsmsk,
  bzhi,
  pdep,
  pext,
  rorx,
  shlx,
  shrx,
  sarx
};
enum class Form { reg, load, store, imm };
template <class T> struct Pair {
  T x, y;
  unsigned carry;
};
template <class T> Pair<T> inputs(unsigned i) {
  constexpr T max = mask<T>, hi = sign<T>, lo = hi - 1;
  const Pair<T> rows[] = {{0, 0, 0},
                          {max, 1, 0},
                          {lo, 1, 0},
                          {hi, 1, 0},
                          {hi, hi, 0},
                          {0, 1, 1},
                          {max, 0, 1},
                          {15, 1, 1},
                          {T(alternating), T(~alternating), 0},
                          {T(0x43), T(0x12), 1}};
  return rows[i];
}
template <Op op, class T, Form form> unsigned char binary(unsigned i) {
  auto [x, y, cin] = inputs<T>(i);
  U a = x, b = form == Form::imm ? 1 : y, flags;
#define BINARY(code)                                                                               \
  do {                                                                                             \
    if constexpr (form == Form::store)                                                             \
      asm volatile(INITIAL code " %[src],%[dst]" SNAPSHOT                                          \
                   : [dst] "+m"(x), [flags] "=&r"(flags)                                           \
                   : [src] "q"(y), [carry] "r"(cin)                                                \
                   : "cc", "memory");                                                              \
    else if constexpr (form == Form::load)                                                         \
      asm volatile(INITIAL code " %[src],%[dst]" SNAPSHOT                                          \
                   : [dst] "+&q"(x), [flags] "=&r"(flags)                                          \
                   : [src] "m"(y), [carry] "r"(cin)                                                \
                   : "cc", "memory");                                                              \
    else if constexpr (form == Form::imm)                                                          \
      asm volatile(INITIAL code " $1,%[dst]" SNAPSHOT                                              \
                   : [dst] "+&q"(x), [flags] "=&r"(flags)                                          \
                   : [carry] "r"(cin)                                                              \
                   : "cc", "memory");                                                              \
    else                                                                                           \
      asm volatile(INITIAL code " %[src],%[dst]" SNAPSHOT                                          \
                   : [dst] "+&q"(x), [flags] "=&r"(flags)                                          \
                   : [src] "q"(y), [carry] "r"(cin)                                                \
                   : "cc", "memory");                                                              \
  } while (false)
  if constexpr (op == Op::add)
    BINARY("add");
  if constexpr (op == Op::adc)
    BINARY("adc");
  if constexpr (op == Op::sub)
    BINARY("sub");
  if constexpr (op == Op::sbb)
    BINARY("sbb");
  if constexpr (op == Op::cmp)
    BINARY("cmp");
  if constexpr (op == Op::and_)
    BINARY("and");
  if constexpr (op == Op::or_)
    BINARY("or");
  if constexpr (op == Op::xor_)
    BINARY("xor");
  if constexpr (op == Op::test) {
    // TEST encodes the memory operand as r/m, independent of argument order.
    if constexpr (form == Form::load)
      asm volatile(INITIAL "test %[dst],%[src]" SNAPSHOT
                   : [flags] "=&r"(flags)
                   : [dst] "q"(x), [src] "m"(y), [carry] "r"(cin)
                   : "cc", "memory");
    else
      BINARY("test");
  }
  if constexpr (op == Op::mov)
    BINARY("mov");
#undef BINARY
  if constexpr (op == Op::mov)
    return verify(x, b, flags, cin, C);
  if constexpr (op == Op::and_ || op == Op::or_ || op == Op::xor_ || op == Op::test) {
    U r = op == Op::or_ ? (a | b) : op == Op::xor_ ? (a ^ b) : (a & b);
    return verify(x, op == Op::test ? a : r, flags, common_flags<T>(r), logical);
  }
  constexpr bool subtract = op == Op::sub || op == Op::sbb || op == Op::cmp;
  unsigned extra = (op == Op::adc || op == Op::sbb) ? cin : 0;
  Signed delta = Signed(b) + extra;
  Signed sr = signed_value<T>(a) + (subtract ? -1 : 1) * (signed_value<T>(b) + extra);
  Signed exact = Signed(a) + (subtract ? -delta : delta);
  U r = T(exact);
  U f = common_flags<T>(r);
  if (sr < -Signed(sign<T>) || sr >= Signed(sign<T>))
    f |= O;
  if (exact < 0 || exact > Signed(mask<T>))
    f |= C;
  if ((a ^ b ^ r) & 16)
    f |= A;
  return verify(x, op == Op::cmp ? a : r, flags, f, arithmetic);
}

template <Op op, class T> unsigned char unary(unsigned i) {
  auto [x, y, cin] = inputs<T>(i);
  (void)y;
  U flags, a = x;
#define UNARY(code)                                                                                \
  asm volatile(INITIAL code " %[dst]" SNAPSHOT                                                     \
               : [dst] "+&q"(x), [flags] "=&r"(flags)                                              \
               : [carry] "r"(cin)                                                                  \
               : "cc", "memory")
  if constexpr (op == Op::inc)
    UNARY("inc");
  if constexpr (op == Op::dec)
    UNARY("dec");
  if constexpr (op == Op::neg)
    UNARY("neg");
  if constexpr (op == Op::not_)
    UNARY("not");
#undef UNARY
  if constexpr (op == Op::not_)
    return verify(x, T(~a), flags, cin, C);
  U r = T(op == Op::inc ? a + 1 : op == Op::dec ? a - 1 : 0 - a);
  U f = common_flags<T>(r);
  if ((op == Op::neg) ? a != 0 : cin != 0)
    f |= C;
  if (a == (op == Op::inc ? sign<T> - 1 : sign<T>))
    f |= O;
  if ((a ^ r) & 16)
    f |= A;
  return verify(x, r, flags, f, arithmetic);
}
template <Op op, class T> unsigned char shift(unsigned i) {
  const unsigned counts[] = {0, 1, 2, width<T> - 1, width<T>, width<T> + 1, 255};
  unsigned count = counts[i];
  T x = T(alternating), y = T(0x63bf427551d43d85ull);
  U a = x, b = y, flags;
#define SHIFT(code)                                                                                \
  asm volatile(BASE code " %%cl,%[dst]" SNAPSHOT                                                   \
               : [dst] "+&q"(x), [flags] "=&r"(flags)                                              \
               : "c"(count)                                                                        \
               : "cc", "memory")
  if constexpr (op == Op::shl)
    SHIFT("shl");
  if constexpr (op == Op::shr)
    SHIFT("shr");
  if constexpr (op == Op::sar)
    SHIFT("sar");
  if constexpr (op == Op::rol)
    SHIFT("rol");
  if constexpr (op == Op::ror)
    SHIFT("ror");
  if constexpr (op == Op::rcl)
    SHIFT("rcl");
  if constexpr (op == Op::rcr)
    SHIFT("rcr");
#undef SHIFT
#define DOUBLE_SHIFT(code)                                                                         \
  asm volatile(BASE code " %%cl,%[src],%[dst]" SNAPSHOT                                            \
               : [dst] "+&q"(x), [flags] "=&r"(flags)                                              \
               : [src] "q"(y), "c"(count)                                                          \
               : "cc", "memory")
  if constexpr (op == Op::shld)
    DOUBLE_SHIFT("shld");
  if constexpr (op == Op::shrd)
    DOUBLE_SHIFT("shrd");
#undef DOUBLE_SHIFT
  unsigned n = count & (width<T> == 64 ? 63 : 31);
  constexpr bool left = op == Op::shl || op == Op::rol || op == Op::rcl || op == Op::shld;
  constexpr bool rotate = op == Op::rol || op == Op::ror || op == Op::rcl || op == Op::rcr;
  U f = C | P | Z;
  if (!n)
    return verify(x, a, flags, f, arithmetic);
  bool carry = true;
  for (unsigned j = 0; j < n; ++j) {
    bool last = left ? (a & sign<T>) : (a & 1);
    bool bit = false;
    if (rotate)
      bit = (op == Op::rol || op == Op::ror) ? last : carry;
    if (op == Op::sar)
      bit = a & sign<T>;
    if (op == Op::shld) {
      bit = b & sign<T>;
      b = T(b << 1);
    }
    if (op == Op::shrd) {
      bit = b & 1;
      b >>= 1;
    }
    a = left ? T((a << 1) | unsigned(bit)) : ((a >> 1) | (bit ? sign<T> : 0));
    carry = last;
  }
  U defined = rotate ? arithmetic : logical;
  if (!rotate)
    f = common_flags<T>(a);
  f = (f & ~C) | (carry ? C : 0);
  if (!rotate && n >= width<T> && op != Op::sar)
    defined &= ~C;
  if (n == 1) {
    bool high = a & sign<T>, next = a & (sign<T> >> 1);
    if (left ? high != carry : high != next)
      f |= O;
  } else
    defined &= ~O;
  return verify(x, a, flags, f, defined);
}
template <Op op, class T> unsigned char product(unsigned i) {
  constexpr bool div = op == Op::div_ || op == Op::idiv;
  constexpr bool signed_op = op == Op::imul || op == Op::idiv || op == Op::imul2;
  auto [x, y, cin] = inputs<T>(i);
  (void)cin;
  if (div && y == 0)
    y = 3;
  U lo = x, hi = 0, flags;
  Signed left = signed_op ? signed_value<T>(x) : Signed(x);
  Signed right = signed_op ? signed_value<T>(y) : Signed(y);
  if (div && left < 0) {
    hi = mask<T>;
    if constexpr (sizeof(T) == 1)
      lo |= 0xff00;
  }
  if constexpr (op == Op::imul2) {
    asm volatile("imul %[y],%[x]" SNAPSHOT
                 : [x] "+&r"(x), [flags] "=&r"(flags)
                 : [y] "r"(y)
                 : "memory", "cc");
    lo = x;
  } else {
#define PRODUCT(code)                                                                              \
  asm volatile(code " %[y]" SNAPSHOT                                                               \
               : "+&a"(lo), "+&d"(hi), [flags] "=&r"(flags)                                        \
               : [y] "q"(y)                                                                        \
               : "memory", "cc")
    if constexpr (op == Op::mul)
      PRODUCT("mul");
    if constexpr (op == Op::imul)
      PRODUCT("imul");
    if constexpr (op == Op::div_)
      PRODUCT("div");
    if constexpr (op == Op::idiv)
      PRODUCT("idiv");
#undef PRODUCT
    if constexpr (sizeof(T) == 1)
      hi = lo >> 8;
  }
  if (div) {
    if (auto rc = verify(T(lo), T(left / right)))
      return rc;
    return verify(T(hi), T(left % right));
  }
  Wide full = signed_op ? Wide(left * right) : Wide(x) * Wide(y);
  bool overflow = signed_op ? left * right != signed_value<T>(T(full)) : full > mask<T>;
  if (auto rc = verify(T(lo), T(full), flags, overflow ? C | O : 0, C | O))
    return rc;
  if constexpr (op != Op::imul2)
    return verify(T(hi), T(full >> width<T>));
  return 0;
}

static bool feature(unsigned leaf, unsigned reg, unsigned bit) {
  unsigned a, b, c, d;
  if (!__get_cpuid_count(leaf, 0, &a, &b, &c, &d))
    return false;
  return ((reg == 1 ? b : c) >> bit) & 1;
}
template <Op op, class T> unsigned char bit_op(unsigned i) {
  if constexpr (op == Op::popcnt) {
    if (!feature(1, 2, 23))
      return 13;
  }
  if constexpr (op == Op::lzcnt) {
    if (!feature(0x80000001u, 2, 5))
      return 13;
  }
  if constexpr (op == Op::tzcnt || op == Op::blsi || op == Op::blsmsk || op == Op::blsr ||
                op == Op::andn)
    if (!feature(7, 1, 3))
      return 13;
  if constexpr (op == Op::pext || op == Op::pdep || op == Op::bzhi || op == Op::rorx ||
                op == Op::shlx || op == Op::shrx || op == Op::sarx)
    if (!feature(7, 1, 8))
      return 13;
  auto [x, y, cin] = inputs<T>(i);
  (void)cin;
  U a = x, b = y, flags = 0;
  unsigned index = b % (width<T>);
  U bit = U(1) << index;
  if constexpr (op == Op::bt || op == Op::btc || op == Op::btr || op == Op::bts) {
#define BIT_TEST(code)                                                                             \
  asm volatile(code " %[y],%[x]" SNAPSHOT                                                          \
               : [x] "+&r"(x), [flags] "=&r"(flags)                                                \
               : [y] "r"(y)                                                                        \
               : "memory", "cc")
    if constexpr (op == Op::bt)
      BIT_TEST("bt");
    if constexpr (op == Op::btc)
      BIT_TEST("btc");
    if constexpr (op == Op::btr)
      BIT_TEST("btr");
    if constexpr (op == Op::bts)
      BIT_TEST("bts");
#undef BIT_TEST
    U wanted = op == Op::btc ? a ^ bit : op == Op::btr ? a & ~bit : op == Op::bts ? a | bit : a;
    return verify(x, wanted, flags, (a & bit) ? C : 0, C);
  }
  if constexpr (op == Op::bswap) {
    asm volatile("bswap %0" : "+r"(x));
    U r = 0;
    for (unsigned j = 0; j < sizeof(T); ++j) {
      r = (r << 8) | (a & 255);
      a >>= 8;
    }
    return verify(x, r);
  }
  unsigned leading = 0, trailing = 0, ones = 0;
  for (unsigned j = 0; j < width<T>; ++j) {
    if ((a >> j) & 1)
      ++ones;
    else if (!ones)
      ++trailing;
    if (a >> j)
      leading = 0;
    else
      ++leading;
  }
  T out = 0;
#define COUNT(code)                                                                                \
  asm volatile(code " %[x],%[out]" SNAPSHOT                                                        \
               : [out] "=&r"(out), [flags] "=&r"(flags)                                            \
               : [x] "r"(x)                                                                        \
               : "memory", "cc")
  if constexpr (op == Op::bsf)
    COUNT("bsf");
  if constexpr (op == Op::bsr)
    COUNT("bsr");
  if constexpr (op == Op::popcnt)
    COUNT("popcnt");
  if constexpr (op == Op::lzcnt)
    COUNT("lzcnt");
  if constexpr (op == Op::tzcnt)
    COUNT("tzcnt");
  if constexpr (op == Op::blsi)
    COUNT("blsi");
  if constexpr (op == Op::blsr)
    COUNT("blsr");
  if constexpr (op == Op::blsmsk)
    COUNT("blsmsk");
#undef COUNT
  if constexpr (op == Op::bsf || op == Op::bsr) {
    if (a == 0)
      return verify(0, 0, flags, Z, Z);
    return verify(out, op == Op::bsf ? trailing : width<T> - 1 - leading, flags, 0, Z);
  }
  if constexpr (op == Op::popcnt)
    return verify(out, ones, flags, a ? 0 : Z, arithmetic);
  if constexpr (op == Op::lzcnt || op == Op::tzcnt) {
    U n = op == Op::tzcnt ? trailing : leading;
    return verify(out, n, flags, (a ? 0 : C) | (n ? 0 : Z), C | Z);
  }
  if constexpr (op == Op::blsi || op == Op::blsr || op == Op::blsmsk) {
    T v = op == Op::blsi ? T(a & -a) : op == Op::blsr ? T(a & (a - 1)) : T(a ^ (a - 1));
    return verify(out, v, flags, common_flags<T>(v) | ((op == Op::blsi ? a != 0 : a == 0) ? C : 0),
                  C | Z | O | S);
  }
#define TERNARY(code)                                                                              \
  asm volatile(code " %[y],%[x],%[out]" SNAPSHOT                                                   \
               : [out] "=&r"(out), [flags] "=&r"(flags)                                            \
               : [x] "r"(x), [y] "r"(y)                                                            \
               : "cc", "memory")
  if constexpr (op == Op::andn)
    TERNARY("andn");
  if constexpr (op == Op::pext)
    TERNARY("pext");
  if constexpr (op == Op::pdep)
    TERNARY("pdep");
  if constexpr (op == Op::shlx)
    TERNARY("shlx");
  if constexpr (op == Op::shrx)
    TERNARY("shrx");
  if constexpr (op == Op::sarx)
    TERNARY("sarx");
#undef TERNARY
  if constexpr (op == Op::andn)
    return verify(out, ~a & b, flags, common_flags<T>(~a & b), C | O | S | Z);
  if constexpr (op == Op::shlx)
    return verify(out, T(a << index));
  if constexpr (op == Op::shrx)
    return verify(out, a >> index);
  if constexpr (op == Op::sarx)
    return verify(out, T(signed_value<T>(a) >> index));
  if constexpr (op == Op::rorx) {
    asm volatile("rorx $3,%1,%0" : "=r"(out) : "r"(x));
    return verify(out, T((a >> 3) | (a << (width<T> - 3))));
  }
  if constexpr (op == Op::bzhi) {
    asm volatile("bzhi %[idx],%[x],%[out]" SNAPSHOT
                 : [out] "=&r"(out), [flags] "=&r"(flags)
                 : [idx] "r"(y), [x] "r"(x)
                 : "cc", "memory");
    unsigned n = b & 255;
    U r = n >= width<T> ? a : a & ((U(1) << n) - 1);
    return verify(out, r, flags, common_flags<T>(r) | (n >= width<T> ? C : 0), C | S | Z | O);
  }
  U r = 0;
  for (unsigned p = 0, q = 0; p < width<T>; ++p)
    if ((b >> p) & 1) {
      if (op == Op::pext)
        r |= ((a >> p) & 1) << q;
      else
        r |= ((a >> q) & 1) << p;
      ++q;
    }
  return verify(out, r);
}

template <Op op, class T> unsigned char exchange(unsigned i) {
  auto [x, y, cin] = inputs<T>(i);
  (void)cin;
  U a = x, b = y;
  if constexpr (op == Op::xchg) {
    asm volatile("xchg %0,%1" : "+m"(x), "+q"(y)::"memory");
    if (auto rc = verify(x, b))
      return rc;
    return verify(y, a);
  }
  if constexpr (op == Op::xadd) {
    U observed;
    asm volatile("lock xadd %1,%0" SNAPSHOT
                 : "+m"(x), "+q"(y), [flags] "=&r"(observed)::"memory", "cc");
    Signed sum = signed_value<T>(a) + signed_value<T>(b);
    U wanted = T(a + b), flags = common_flags<T>(wanted);
    if (Wide(a) + b > mask<T>)
      flags |= C;
    if (sum < -Signed(sign<T>) || sum >= Signed(sign<T>))
      flags |= O;
    if ((a ^ b ^ wanted) & 16)
      flags |= A;
    if (auto rc = verify(x, wanted, observed, flags, arithmetic))
      return rc;
    return verify(y, a);
  }
  T expected = i % 2 ? T(~x) : x;
  U flags;
  asm volatile("lock cmpxchg %[src],%[dst]" SNAPSHOT
               : [dst] "+m"(x), "+a"(expected), [flags] "=&r"(flags)
               : [src] "q"(y)
               : "cc", "memory");
  U compared = i % 2 ? T(~a) : a, diff = T(compared - a), wanted = common_flags<T>(diff);
  if (compared < a)
    wanted |= C;
  if ((compared ^ a ^ diff) & 16)
    wanted |= A;
  Signed delta = signed_value<T>(compared) - signed_value<T>(a);
  if (delta < -Signed(sign<T>) || delta >= Signed(sign<T>))
    wanted |= O;
  if (auto rc = verify(x, i % 2 ? a : b, flags, wanted, arithmetic))
    return rc;
  return verify(expected, a);
}

#include "isa_x86/special.hpp"

#define TC(id, fn, condition) {"isa.x86_64." #id, fn, condition},
#define CASES(id, fn)                                                                              \
  TC(id.zero, fn, 0)                                                                               \
  TC(id.ones, fn, 1) TC(id.signed_max, fn, 2) TC(id.signed_min, fn, 3) TC(id.high_pair, fn, 4)     \
      TC(id.borrow, fn, 5) TC(id.carry, fn, 6) TC(id.nibble, fn, 7) TC(id.alternating, fn, 8)      \
          TC(id.mixed, fn, 9)
#define SIZE4(m, name, id)                                                                         \
  m(name, id, uint8_t, 8) m(name, id, uint16_t, 16) m(name, id, uint32_t, 32)                      \
      m(name, id, uint64_t, 64)
#define SIZE3(m, name, id)                                                                         \
  m(name, id, uint16_t, 16) m(name, id, uint32_t, 32) m(name, id, uint64_t, 64)
#define SIZE2(m, name, id) m(name, id, uint32_t, 32) m(name, id, uint64_t, 64)
#define BIN(name, id, T, w)                                                                        \
  CASES(name.rr##w, (binary<Op::id, T, Form::reg>))                                                \
  CASES(name.rm##w, (binary<Op::id, T, Form::load>))                                               \
  CASES(name.mr##w, (binary<Op::id, T, Form::store>))                                              \
  CASES(name.ri##w, (binary<Op::id, T, Form::imm>))
#define UNI(name, id, T, w) CASES(name.r##w, (unary<Op::id, T>))
#define ROT(name, id, T, w)                                                                        \
  TC(name.r##w##_cl.zero, (shift<Op::id, T>), 0)                                                   \
  TC(name.r##w##_cl.one, (shift<Op::id, T>), 1) TC(name.r##w##_cl.two, (shift<Op::id, T>), 2)      \
      TC(name.r##w##_cl.width_minus_one, (shift<Op::id, T>), 3)                                    \
          TC(name.r##w##_cl.width, (shift<Op::id, T>), 4)
#define SHIFT_ALL(name, id, T, w)                                                                  \
  ROT(name, id, T, w)                                                                              \
  TC(name.r##w##_cl.width_plus_one, (shift<Op::id, T>), 5)                                         \
  TC(name.r##w##_cl.maximum, (shift<Op::id, T>), 6)
#define MUL(name, id, T, w) CASES(name.r##w, (product<Op::id, T>))
#define IMUL(name, id, T, w) CASES(name.rr##w, (product<Op::id, T>))
#define BIT(name, id, T, w) CASES(name.r##w, (bit_op<Op::id, T>))
#define MEM(name, id, T, w) CASES(name.mr##w, (exchange<Op::id, T>))
// clang-format off
constexpr Test tests[] = {
    SIZE4(BIN, add, add)
    SIZE4(BIN, adc, adc)
    SIZE4(BIN, sub, sub)
    SIZE4(BIN, sbb, sbb)
    SIZE4(BIN, cmp, cmp)
    SIZE4(BIN, and, and_)
    SIZE4(BIN, or, or_)
    SIZE4(BIN, xor, xor_)
    SIZE4(BIN, mov, mov)
    SIZE4(BIN, test, test)
    SIZE4(UNI, inc, inc)
    SIZE4(UNI, dec, dec)
    SIZE4(UNI, neg, neg)
    SIZE4(UNI, not, not_)
    SIZE4(SHIFT_ALL, shl, shl)
    SIZE4(SHIFT_ALL, shr, shr)
    SIZE4(SHIFT_ALL, sar, sar)
    SIZE4(SHIFT_ALL, rol, rol)
    SIZE4(SHIFT_ALL, ror, ror)
    SIZE4(SHIFT_ALL, rcl, rcl)
    SIZE4(SHIFT_ALL, rcr, rcr)
    SIZE3(ROT, shld, shld)
    SIZE3(ROT, shrd, shrd)
    SIZE4(MUL, mul, mul)
    SIZE4(MUL, imul, imul)
    SIZE3(IMUL, imul, imul2)
    SIZE4(MUL, div, div_)
    SIZE4(MUL, idiv, idiv)
    SIZE3(BIT, bt, bt)
    SIZE3(BIT, btc, btc)
    SIZE3(BIT, btr, btr)
    SIZE3(BIT, bts, bts)
    SIZE3(BIT, bsr, bsr)
    SIZE3(BIT, bsf, bsf)
    SIZE3(BIT, popcnt, popcnt)
    SIZE3(BIT, tzcnt, tzcnt)
    SIZE3(BIT, lzcnt, lzcnt)
    SIZE2(BIT, bswap, bswap)
    SIZE2(BIT, andn, andn)
    SIZE2(BIT, blsi, blsi)
    SIZE2(BIT, blsr, blsr)
    SIZE2(BIT, blsmsk, blsmsk)
    SIZE2(BIT, bzhi, bzhi)
    SIZE2(BIT, pext, pext)
    SIZE2(BIT, pdep, pdep)
    SIZE2(BIT, rorx, rorx)
    SIZE2(BIT, shlx, shlx)
    SIZE2(BIT, shrx, shrx)
    SIZE2(BIT, sarx, sarx)
    SIZE4(MEM, xadd, xadd)
    SIZE4(MEM, xchg, xchg)
    SIZE4(MEM, cmpxchg, cmpxchg)
#include "isa_x86/special.inc"
};
// clang-format on
} // namespace
size_t count() { return std::size(tests); }
const char *name(size_t i) { return i < count() ? tests[i].id : nullptr; }
unsigned char run(size_t i) { return i < count() ? tests[i].execute(tests[i].condition) : 2; }
#else
size_t count() { return 0; }
const char *name(size_t) { return nullptr; }
unsigned char run(size_t) { return 2; }
#endif
} // namespace isa_x86
EXPORT_SUITE(isa_x86);
