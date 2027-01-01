enum class Cond { o, no, b, nb, z, nz, be, nbe, s, ns, p, np, l, nl, le, nle };
enum class Style { jump, set, move };
template <Cond cond, Style style, class T> unsigned char conditional(unsigned i) {
  auto [x, y, carry] = inputs<T>(i);
  (void)carry;
  Signed difference = signed_value<T>(x) - signed_value<T>(y);
  bool overflow = difference < -Signed(sign<T>) || difference >= Signed(sign<T>);
  U f = common_flags<T>(T(difference));
  bool result = false;
  switch (cond) {
  case Cond::o:
    result = overflow;
    break;
  case Cond::no:
    result = !overflow;
    break;
  case Cond::b:
    result = x < y;
    break;
  case Cond::nb:
    result = x >= y;
    break;
  case Cond::z:
    result = x == y;
    break;
  case Cond::nz:
    result = x != y;
    break;
  case Cond::be:
    result = x <= y;
    break;
  case Cond::nbe:
    result = x > y;
    break;
  case Cond::s:
    result = f & S;
    break;
  case Cond::ns:
    result = !(f & S);
    break;
  case Cond::p:
    result = f & P;
    break;
  case Cond::np:
    result = !(f & P);
    break;
  case Cond::l:
    result = difference < 0;
    break;
  case Cond::nl:
    result = difference >= 0;
    break;
  case Cond::le:
    result = difference <= 0;
    break;
  case Cond::nle:
    result = difference > 0;
    break;
  }
  T out = 0, one = 1;
#define COND_CALL(id)                                                                              \
  if constexpr (cond == Cond::id) {                                                                \
    if constexpr (style == Style::jump)                                                            \
      asm volatile("cmp %2,%1\n\tj" #id " 1f\n\tjmp 2f\n1: mov $1,%0\n2:"                          \
                   : "+&r"(out)                                                                    \
                   : "r"(x), "r"(y)                                                                \
                   : "cc");                                                                        \
    if constexpr (style == Style::set)                                                             \
      asm volatile("cmp %2,%1\n\tset" #id " %b0" : "+&q"(out) : "r"(x), "r"(y) : "cc");            \
    if constexpr (style == Style::move)                                                            \
      asm volatile("cmp %2,%1\n\tcmov" #id " %3,%0"                                                \
                   : "+&r"(out)                                                                    \
                   : "r"(x), "r"(y), "r"(one)                                                      \
                   : "cc");                                                                        \
  }
  COND_CALL(o)
  COND_CALL(no) COND_CALL(b) COND_CALL(nb) COND_CALL(z) COND_CALL(nz) COND_CALL(be) COND_CALL(nbe)
      COND_CALL(s) COND_CALL(ns) COND_CALL(p) COND_CALL(np) COND_CALL(l) COND_CALL(nl) COND_CALL(le)
          COND_CALL(nle)
#undef COND_CALL
              return verify(out, result);
}

enum class Extra {
  cbw,
  cwde,
  cdqe,
  cwd,
  cdq,
  cqo,
  movsx,
  movzx,
  movsxd,
  lea,
  clc,
  stc,
  cmc,
  cld,
  std_,
  lahf,
  sahf,
  cmpxchg8b,
  cmpxchg16b,
  movbe,
  mulx,
  bextr,
  adcx,
  adox
};
template <Extra op, class T> unsigned char extra(unsigned i) {
  auto [x, y, carry] = inputs<T>(i);
  U a = x, b = y, flags = 0, result = 0;
  if constexpr (op == Extra::cbw) {
    asm volatile("cbtw" : "=a"(result) : "a"(a));
    return verify(uint16_t(result), uint16_t(signed_value<T>(a)));
  }
  if constexpr (op == Extra::cwde) {
    asm volatile("cwtl" : "=a"(result) : "a"(a));
    return verify(result, uint32_t(signed_value<T>(a)));
  }
  if constexpr (op == Extra::cdqe) {
    asm volatile("cltq" : "=a"(result) : "a"(a));
    return verify(result, U(signed_value<T>(a)));
  }
  if constexpr (op == Extra::cwd) {
    asm volatile("cwtd" : "=d"(result) : "a"(a));
    return verify(uint16_t(result), a & sign<T> ? mask<T> : 0);
  }
  if constexpr (op == Extra::cdq) {
    asm volatile("cltd" : "=d"(result) : "a"(a));
    return verify(uint32_t(result), a & sign<T> ? mask<T> : 0);
  }
  if constexpr (op == Extra::cqo) {
    asm volatile("cqto" : "=d"(result) : "a"(a));
    return verify(result, a & sign<T> ? mask<T> : 0);
  }
  if constexpr (op == Extra::movsx || op == Extra::movsxd) {
    if constexpr (sizeof(T) == 1)
      asm volatile("movsbq %1,%0" : "=r"(result) : "q"(x));
    if constexpr (sizeof(T) == 2)
      asm volatile("movswq %1,%0" : "=r"(result) : "r"(x));
    if constexpr (sizeof(T) == 4)
      asm volatile("movslq %1,%0" : "=r"(result) : "r"(x));
    return verify(result, U(signed_value<T>(a)));
  }
  if constexpr (op == Extra::movzx) {
    if constexpr (sizeof(T) == 1)
      asm volatile("movzbq %1,%0" : "=r"(result) : "q"(x));
    if constexpr (sizeof(T) == 2)
      asm volatile("movzwq %1,%0" : "=r"(result) : "r"(x));
    return verify(result, a);
  }
  if constexpr (op == Extra::lea) {
    asm volatile("leaq -17(%1,%2,8),%0" : "=r"(result) : "r"(a), "r"(b));
    return verify(result, a + 8 * b - 17);
  }
  if constexpr (op == Extra::clc || op == Extra::stc || op == Extra::cmc) {
    if constexpr (op == Extra::clc)
      asm volatile("stc\n\tclc" SNAPSHOT : [flags] "=&r"(flags)::"cc", "memory");
    if constexpr (op == Extra::stc)
      asm volatile("clc\n\tstc" SNAPSHOT : [flags] "=&r"(flags)::"cc", "memory");
    if constexpr (op == Extra::cmc)
      asm volatile("bt $0,%1\n\tcmc" SNAPSHOT : [flags] "=&r"(flags) : "r"(carry) : "cc", "memory");
    return verify(flags & C, op == Extra::clc ? 0 : op == Extra::stc ? 1 : !carry);
  }
  if constexpr (op == Extra::std_ || op == Extra::cld) {
    if constexpr (op == Extra::std_)
      asm volatile("std" SNAPSHOT "\n\tcld" : [flags] "=&r"(flags)::"cc", "memory");
    if constexpr (op == Extra::cld)
      asm volatile("std\n\tcld" SNAPSHOT : [flags] "=&r"(flags)::"cc", "memory");
    return verify((flags >> 10) & 1, op == Extra::std_);
  }
  if constexpr (op == Extra::lahf || op == Extra::sahf) {
    if (!feature(0x80000001u, 2, 0))
      return 13;
    if constexpr (op == Extra::lahf) {
      asm volatile(BASE "lahf" : "=a"(result)::"cc");
      return verify((result >> 8) & 255, Z | P | C | 2);
    }
    asm volatile("sahf" SNAPSHOT : [flags] "=&r"(flags) : "a"(a << 8) : "cc", "memory");
    return verify(0, 0, flags, a, C | P | A | Z | S);
  }
  if constexpr (op == Extra::movbe) {
    if (!feature(1, 2, 22))
      return 13;
    T r;
    asm volatile("movbe %1,%0" : "=r"(r) : "m"(x));
    U v = 0;
    for (unsigned j = 0; j < sizeof(T); ++j) {
      v = (v << 8) | (a & 255);
      a >>= 8;
    }
    return verify(r, v);
  }
  if constexpr (op == Extra::mulx) {
    if (!feature(7, 1, 8))
      return 13;
    T low, high;
    asm volatile("mulx %3,%0,%1" : "=&r"(low), "=&r"(high) : "d"(x), "r"(y));
    if (auto rc = verify(low, T(Wide(a) * b)))
      return rc;
    return verify(high, T((Wide(a) * b) >> width<T>));
  }
  if constexpr (op == Extra::bextr) {
    if (!feature(7, 1, 3))
      return 13;
    T control = T(0x0803), r;
    asm volatile("bextr %[ctrl],%[src],%[dst]" SNAPSHOT
                 : [dst] "=&r"(r), [flags] "=&r"(flags)
                 : [ctrl] "r"(control), [src] "r"(x)
                 : "cc", "memory");
    U expected = (a >> 3) & 255;
    return verify(r, expected, flags, expected ? 0 : Z, C | Z | O);
  }
  if constexpr (op == Extra::adcx || op == Extra::adox) {
    if (!feature(7, 1, 19))
      return 13;
    unsigned start = carry ? 0x7fffffff : 0;
    if constexpr (op == Extra::adcx)
      asm volatile(INITIAL "adcx %[src],%[dst]" SNAPSHOT
                   : [dst] "+&r"(x), [flags] "=&r"(flags)
                   : [carry] "r"(carry), [src] "r"(y)
                   : "cc", "memory");
    else
      asm volatile("addl $1,%[start]\n\tadox %[src],%[dst]" SNAPSHOT
                   : [start] "+&r"(start), [dst] "+&r"(x), [flags] "=&r"(flags)
                   : [src] "r"(y)
                   : "cc", "memory");
    Wide sum = Wide(a) + b + carry;
    U bit = op == Extra::adcx ? C : O;
    return verify(x, T(sum), flags, (sum >> width<T>) ? bit : 0, bit);
  }
  return 10;
}

template <class T> unsigned char wide_compare(unsigned i) {
  if constexpr (sizeof(T) == 8) {
    if (!feature(1, 2, 13))
      return 13;
  } else {
    unsigned a, b, c, d;
    if (!__get_cpuid_count(1, 0, &a, &b, &c, &d) || !(d & (1u << 8)))
      return 13;
  }
  struct alignas(2 * sizeof(T)) Both {
    T lo, hi;
  };
  Both memory{5, 9};
  T oldlo = 5, oldhi = i ? 6 : 9;
  U flags;
#define CMP_DOUBLE(opcode)                                                                         \
  asm volatile("lock " opcode " %[dst]" SNAPSHOT                                                   \
               : [dst] "+m"(memory), "+a"(oldlo), "+d"(oldhi), [flags] "=&r"(flags)                \
               : "b"(T(23)), "c"(T(47))                                                            \
               : "cc", "memory")
  if constexpr (sizeof(T) == 8)
    CMP_DOUBLE("cmpxchg16b");
  else
    CMP_DOUBLE("cmpxchg8b");
#undef CMP_DOUBLE
  if (auto rc = verify(memory.lo, i ? 5 : 23, flags, i ? 0 : Z, Z))
    return rc;
  if (auto rc = verify(memory.hi, i ? 9 : 47))
    return rc;
  if (auto rc = verify(oldlo, 5))
    return rc;
  return verify(oldhi, 9);
}
