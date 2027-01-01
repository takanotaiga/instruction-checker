#include "registry.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>
#if defined(__aarch64__) && defined(__linux__)
#include <sys/auxv.h>
#elif defined(__aarch64__) && defined(__APPLE__)
#include <sys/sysctl.h>
#endif

namespace isa_arm {
using std::size_t;
#ifdef __aarch64__
using U = uint64_t;
using Wide = unsigned __int128;
struct Result {
  U value, flags;
};
struct Input {
  U a, b, d, flags, mask, sign;
  unsigned bits;
  Result keep(U value) const { return {value & mask, flags}; }
  Result logic(U value) const {
    value &= mask;
    return {value, (value & sign) ? 8U : value == 0 ? 4U : 0U};
  }
  Result sum(U lhs, U rhs, bool subtract, bool carry, bool update) const {
    lhs &= mask;
    rhs = (subtract ? ~rhs : rhs) & mask;
    Wide full = Wide(lhs) + rhs + unsigned(carry);
    U r = U(full) & mask;
    auto f = logic(r).flags;
    if ((full >> bits) != 0)
      f |= 2;
    if ((~(lhs ^ rhs) & (lhs ^ r) & sign) != 0)
      f |= 1;
    return {r, update ? f : flags};
  }
  Result arithmetic(U operand, bool sub, bool chained, bool update) const {
    return sum(a, operand, sub, chained ? (flags & 2) != 0 : sub, update);
  }
  bool cond(unsigned cc) const {
    bool n = flags & 8, z = flags & 4, c = flags & 2, v = flags & 1;
    switch (cc) {
    case 0:
      return z;
    case 1:
      return !z;
    case 2:
      return c;
    case 3:
      return !c;
    case 4:
      return n;
    case 5:
      return !n;
    case 6:
      return v;
    case 7:
      return !v;
    case 8:
      return c && !z;
    case 9:
      return !c || z;
    case 10:
      return n == v;
    case 11:
      return n != v;
    case 12:
      return !z && n == v;
    case 13:
      return z || n != v;
    default:
      return true;
    }
  }
  U asr(U x, unsigned amount) const {
    return ((x & sign) ? mask ^ ((mask ^ x) >> amount) : x >> amount) & mask;
  }
  U ror(U x, unsigned amount) const {
    return amount ? ((x >> amount) | (x << (bits - amount))) & mask : x;
  }
  U divide(bool signed_op) const {
    if (!b)
      return 0;
    if (!signed_op)
      return a / b;
    U left = (a & sign) ? (-a & mask) : a, right = (b & sign) ? (-b & mask) : b;
    U q = left / right;
    return ((a ^ b) & sign) ? -q : q;
  }
};

static U extend(U x, unsigned n) {
  const U bit = U{1} << (n - 1);
  return ((x & ((bit << 1) - 1)) ^ bit) - bit;
}
static U reverse(U x, unsigned bits, unsigned group, unsigned count = 8) {
  U result = 0;
  for (unsigned i = 0; i < bits; i += count) {
    auto offset = group - count - 2 * (i % group) + i;
    result |= ((x >> i) & ((1U << count) - 1)) << offset;
  }
  return result;
}
static U leading(U x, unsigned bits, bool signed_op) {
  unsigned k = signed_op ? 1 : 0;
  if (signed_op && ((x >> (bits - 1)) & 1))
    x = ~x;
  while (k < bits && ((x >> (bits - 1 - k)) & 1) == 0)
    ++k;
  return k - unsigned(signed_op);
}

enum class Feature { base, flagm, flagm2, cssc, hbc };
static bool supported(Feature f) {
  if (f == Feature::base)
    return true;
#ifdef __APPLE__
  constexpr const char *names[] = {"", "hw.optional.arm.FEAT_FlagM", "hw.optional.arm.FEAT_FlagM2",
                                   "hw.optional.arm.FEAT_CSSC", "hw.optional.arm.FEAT_HBC"};
  int present = 0;
  size_t size = sizeof(present);
  return sysctlbyname(names[unsigned(f)], &present, &size, nullptr, 0) == 0 && present != 0;
#elif defined(__linux__)
  // Linux arm64 UAPI bit positions, including kernels newer than libc headers.
  if (f == Feature::flagm)
    return (getauxval(AT_HWCAP) & (1UL << 27)) != 0;
  const unsigned bit = f == Feature::flagm2 ? 7 : f == Feature::cssc ? 34 : 44;
  return (getauxval(AT_HWCAP2) & (1UL << bit)) != 0;
#else
  return false;
#endif
}
static U pop(U value) {
  U total = 0;
  while (value) {
    total += value & 1;
    value >>= 1;
  }
  return total;
}
constexpr U xaflag[] = {8, 2, 3, 6};
static Result setf(const Input &v, unsigned width) {
  const U bit = U{1} << (width - 1);
  U flags = (v.a & bit) ? 8U : 0U;
  if ((v.a & ((bit << 1) - 1)) == 0)
    flags |= 4;
  if ((v.a ^ (v.a >> 1)) & bit)
    flags |= 1;
  return {v.d, flags | (v.flags & 2)};
}
struct Probe {
  const char *name;
  unsigned width;
  Result (*execute)(const Input &, U &);
  Result (*expected)(const Input &, U);
  Feature feature = Feature::base;
};

// x9 / x10 are sources and x11 is the full-width observed destination.
// The input flags vary independently from the source values. Start the upper
// half of every W destination nonzero so a stale upper word cannot pass.
// clang-format off
#define ARM_RUN(code) +[](const Input& v,U& origin)->Result { \
 U out,flags,base; \
 asm volatile("mov x9,%x3\n\tmov x10,%x4\n\tmov x11,%x5\n\tmov x12,sp\n\tmsr nzcv,%x6\n\t" \
               code "\n\tmov %x0,x11\n\tmrs %x1,nzcv\n\tmov %x2,x12" \
   : "=&r"(out),"=&r"(flags),"=&r"(base) \
   : "r"(v.a),"r"(v.b),"r"(v.d | (v.bits==32?0xffffffff00000000ULL:0ULL)),"r"(v.flags<<28) \
   : "x9","x10","x11","x12","x30","memory","cc"); \
 origin=base;return {out,flags>>28}; }
#define ARM_CASE(op, form, bits, code, ...) \
 {"isa.arm64." #op "." #form,bits,ARM_RUN(code), \
 +[]([[maybe_unused]] const Input& v, [[maybe_unused]] U base)->Result {return __VA_ARGS__;}},
#define ARM_BOTH(op, form, operands, ...) \
 ARM_CASE(op,w_##form,32,#op " w11, " operands("w"),__VA_ARGS__) \
 ARM_CASE(op,x_##form,64,#op " x11, " operands("x"),__VA_ARGS__)
#define REG(r) r "9, " r "10"
#define A(r) r "9"
#define ROT(r) REG(r) ", ror #7"
#define LEFT(r) REG(r) ", lsl #3"
#define RIGHT(r) REG(r) ", lsr #5"
#define ARIGHT(r) REG(r) ", asr #7"
#define IMM(r) r "9, #37"
#define HIGH_IMM(r) r "9, #123, lsl #12"
#define ZR(r) r "9, " r "zr"
#define EXTEND(r) r "9, w10, "
#define UXTB(r) EXTEND(r) "uxtb #2"
#define UXTH(r) EXTEND(r) "uxth #1"
#define UXTW(r) EXTEND(r) "uxtw #3"
#define SXTB(r) EXTEND(r) "sxtb #2"
#define SXTH(r) EXTEND(r) "sxth #1"
#define SXTW(r) EXTEND(r) "sxtw #3"
#define ARITH(op,sub,update) \
 ARM_BOTH(op,reg,REG,v.arithmetic(v.b,sub,false,update)) \
 ARM_BOTH(op,zr,ZR,v.arithmetic(0,sub,false,update)) \
 ARM_BOTH(op,imm,IMM,v.arithmetic(37,sub,false,update)) \
 ARM_BOTH(op,imm12,HIGH_IMM,v.arithmetic(123<<12,sub,false,update)) \
 ARM_BOTH(op,lsl,LEFT,v.arithmetic(v.b<<3,sub,false,update)) \
 ARM_BOTH(op,lsr,RIGHT,v.arithmetic(v.b>>5,sub,false,update)) \
 ARM_BOTH(op,asr,ARIGHT,v.arithmetic(v.asr(v.b,7),sub,false,update)) \
 ARM_BOTH(op,uxtb,UXTB,v.arithmetic((v.b&255)<<2,sub,false,update)) \
 ARM_BOTH(op,uxth,UXTH,v.arithmetic((v.b&65535)<<1,sub,false,update)) \
 ARM_BOTH(op,uxtw,UXTW,v.arithmetic((v.b&UINT32_MAX)<<3,sub,false,update)) \
 ARM_BOTH(op,sxtb,SXTB,v.arithmetic(extend(v.b,8)<<2,sub,false,update)) \
 ARM_BOTH(op,sxth,SXTH,v.arithmetic(extend(v.b,16)<<1,sub,false,update)) \
 ARM_BOTH(op,sxtw,SXTW,v.arithmetic(extend(v.b,32)<<3,sub,false,update)) \
 ARM_CASE(op,x_sxtx,64,#op " x11,x9,x10,sxtx #1",v.arithmetic(v.b<<1,sub,false,update)) \
 ARM_CASE(op,x_uxtx,64,#op " x11,x9,x10,uxtx #3",v.arithmetic(v.b<<3,sub,false,update)) \
 ARM_CASE(op,x_sp,64,#op " x11,sp,#16",v.sum(base,16,sub,sub,update)) \
 ARM_CASE(op,w_sp,32,#op " w11,wsp,#16",v.sum(base,16,sub,sub,update))
#define LOG(op,fn,symbol,inv) \
 ARM_BOTH(op,reg,REG,v.fn(v.a symbol inv(v.b))) \
 ARM_BOTH(op,zr,ZR,v.fn(v.a symbol inv(U{0}))) \
 ARM_BOTH(op,lsl,LEFT,v.fn(v.a symbol inv(v.b<<3))) \
 ARM_BOTH(op,lsr,RIGHT,v.fn(v.a symbol inv(v.b>>5))) \
 ARM_BOTH(op,asr,ARIGHT,v.fn(v.a symbol inv(v.asr(v.b,7)))) \
 ARM_BOTH(op,ror,ROT,v.fn(v.a symbol inv(v.ror(v.b,7))))
#define LOG_IMM(op,fn,symbol) \
 ARM_CASE(op,w_imm,32,#op " w11,w9,#0xff00ff00",v.fn(v.a symbol 0xff00ff00)) \
 ARM_CASE(op,x_imm,64,#op " x11,x9,#0xff00ff00ff00ff00",v.fn(v.a symbol 0xff00ff00ff00ff00ULL))

static const Probe probes[]={
 ARITH(add,false,false)
 ARITH(adds,false,true)
 ARITH(sub,true,false)
 ARITH(subs,true,true)
 ARM_BOTH(adc,reg,REG,v.arithmetic(v.b,false,true,false))
 ARM_BOTH(adcs,reg,REG,v.arithmetic(v.b,false,true,true))
 ARM_BOTH(sbc,reg,REG,v.arithmetic(v.b,true,true,false))
 ARM_BOTH(sbcs,reg,REG,v.arithmetic(v.b,true,true,true))
 LOG(and,keep,&,)
 LOG(ands,logic,&,)
 LOG(bic,keep,&,~)
 LOG(bics,logic,&,~)
 LOG(orr,keep,|,)
 LOG(orn,keep,|,~)
 LOG(eor,keep,^,)
 LOG(eon,keep,^,~)
 LOG_IMM(and,keep,&)
 LOG_IMM(ands,logic,&)
 LOG_IMM(orr,keep,|)
 LOG_IMM(eor,keep,^)
 ARM_BOTH(lslv,reg,REG,v.keep(v.a<<(v.b%v.bits)))
 ARM_BOTH(lsrv,reg,REG,v.keep(v.a>>(v.b%v.bits)))
 ARM_BOTH(asrv,reg,REG,v.keep(v.asr(v.a,v.b%v.bits)))
 ARM_BOTH(rorv,reg,REG,v.keep(v.ror(v.a,v.b%v.bits)))
 ARM_BOTH(udiv,reg,REG,v.keep(v.divide(false)))
 ARM_BOTH(sdiv,reg,REG,v.keep(v.divide(true)))
 ARM_BOTH(clz,reg,A,v.keep(leading(v.a,v.bits,false)))
 ARM_BOTH(cls,reg,A,v.keep(leading(v.a,v.bits,true)))
 ARM_BOTH(rbit,reg,A,v.keep(reverse(v.a,v.bits,v.bits,1)))
 ARM_BOTH(rev,reg,A,v.keep(reverse(v.a,v.bits,v.bits)))
 ARM_BOTH(rev16,reg,A,v.keep(reverse(v.a,v.bits,16)))
 ARM_CASE(rev32,x_reg,64,"rev32 x11,x9",v.keep(reverse(v.a,64,32)))
#define ACC(r) REG(r) ", " r "11"
#define ACC_ZERO(r) REG(r) ", " r "zr"
 ARM_BOTH(madd,reg,ACC,v.keep(v.d+v.a*v.b))
 ARM_BOTH(msub,reg,ACC,v.keep(v.d-v.a*v.b))
 ARM_BOTH(madd,zr,ACC_ZERO,v.keep(v.a*v.b))
 ARM_BOTH(msub,zr,ACC_ZERO,v.keep(-v.a*v.b))
 ARM_CASE(smaddl,x_reg,64,"smaddl x11,w9,w10,x11",v.keep(v.d+extend(v.a,32)*extend(v.b,32)))
 ARM_CASE(smsubl,x_reg,64,"smsubl x11,w9,w10,x11",v.keep(v.d-extend(v.a,32)*extend(v.b,32)))
 ARM_CASE(umaddl,x_reg,64,"umaddl x11,w9,w10,x11",v.keep(v.d+U(uint32_t(v.a))*uint32_t(v.b)))
 ARM_CASE(umsubl,x_reg,64,"umsubl x11,w9,w10,x11",v.keep(v.d-U(uint32_t(v.a))*uint32_t(v.b)))
 ARM_CASE(umulh,x_reg,64,"umulh x11,x9,x10",v.keep(U((Wide(v.a)*v.b)>>64)))
 ARM_CASE(smulh,x_reg,64,"smulh x11,x9,x10",v.keep(U((Wide(v.a)*v.b)>>64)-((v.a>>63)?v.b:0)-((v.b>>63)?v.a:0)))
#define MID(r) r "9, #8, #15"
#define WRAP(r) r "9, #28, #3"
#define EXTRACT(r) REG(r) ", #13"
#define MOVIMM(r) "#0x9182, lsl #16"
 ARM_BOTH(ubfm,extract,MID,v.keep((v.a>>8)&255))
 ARM_BOTH(sbfm,extract,MID,v.keep(extend(v.a>>8,8)))
 ARM_BOTH(bfm,extract,MID,v.keep((v.d&~U(255))|((v.a>>8)&255)))
 ARM_BOTH(ubfm,insert,WRAP,v.keep((v.a&15)<<(v.bits-28)))
 ARM_BOTH(sbfm,insert,WRAP,v.keep(extend(v.a,4)<<(v.bits-28)))
 ARM_BOTH(bfm,insert,WRAP,v.keep((v.d&~(U(15)<<(v.bits-28)))|((v.a&15)<<(v.bits-28))))
 ARM_BOTH(extr,imm,EXTRACT,v.keep((v.b>>13)|(v.a<<(v.bits-13))))
 ARM_BOTH(movz,imm,MOVIMM,v.keep(0x91820000))
 ARM_BOTH(movn,imm,MOVIMM,v.keep(~U(0x91820000)))
 ARM_BOTH(movk,imm,MOVIMM,v.keep((v.d&~U(0xffff0000))|0x91820000))
#include "isa_arm/branches.inc"
#include "isa_arm/optional.inc"
};

#include "isa_arm/memory.inc"
// clang-format on
static constexpr const char *vectors[] = {"zero",        "carry",    "overflow",   "negative",
                                          "borrow",      "positive", "high_bit",   "mixed",
                                          "min_div_neg", "all_ones", "shift_mask", "equal",
                                          "even",        "odd",      "pattern",    "flags_set"};
static Input input(unsigned bits, unsigned i) {
  const U m = bits == 32 ? UINT32_MAX : UINT64_MAX, sign = U{1} << (bits - 1);
  const U pairs[][2] = {{0, 0},
                        {m, 1},
                        {sign - 1, 1},
                        {sign, 1},
                        {1, m},
                        {13, 5},
                        {sign, sign},
                        {0x89abcdef01234567ULL, 0x10203040fedcba98ULL},
                        {sign, m},
                        {m, m},
                        {m - 1, bits + 3},
                        {7, 7},
                        {0x8765432101234567ULL, 0x0102030405060708ULL},
                        {0x4781583a3cbc3d2bULL, 15},
                        {0x55aa55aa55aa55aaULL, 0xaa55aa55aa55aa55ULL},
                        {2, 3}};
  static_assert(std::size(pairs) == std::size(vectors));
  return {pairs[i][0] & m,
          pairs[i][1] & m,
          0xfedcba9889abcdefULL | (bits == 32 ? 0xffffffff00000000ULL : 0ULL),
          i,
          m,
          sign,
          bits};
}
constexpr size_t count() {
  return (std::size(probes) + std::size(memory_probes)) * std::size(vectors);
}
const char *name(size_t index) {
  static const auto table = [] {
    std::vector<std::string> names;
    names.reserve(count());
    for (auto &p : probes)
      for (auto v : vectors)
        names.emplace_back(std::string(p.name) + "." + v);
    for (auto &p : memory_probes)
      for (auto v : vectors)
        names.emplace_back(std::string(p.name) + "." + v);
    return names;
  }();
  return index < table.size() ? table[index].c_str() : nullptr;
}
unsigned char run(size_t index) {
  if (index >= count())
    return 2;
  unsigned i = index % std::size(vectors);
  size_t n = index / std::size(vectors);
  if (n >= std::size(probes)) {
    auto v = input(64, i);
    return memory_probes[n - std::size(probes)].run(v.a, v.b) ? 0 : 10;
  }
  auto &p = probes[n];
  if (!supported(p.feature))
    return 13;
  auto v = input(p.width, i);
  U base = 0;
  auto actual = p.execute(v, base);
  auto expected = p.expected(v, base);
  if (actual.value == expected.value && actual.flags == expected.flags)
    return 0;
  std::fprintf(stderr, "a=%llx b=%llx d=%llx NZCV=%x expected=%llx/%llx actual=%llx/%llx\n",
               (unsigned long long)v.a, (unsigned long long)v.b, (unsigned long long)v.d, i,
               (unsigned long long)expected.value, (unsigned long long)expected.flags,
               (unsigned long long)actual.value, (unsigned long long)actual.flags);
  return 10;
}
#else
size_t count() { return 0; }
const char *name(size_t) { return nullptr; }
unsigned char run(size_t) { return 2; }
#endif
} // namespace isa_arm
EXPORT_SUITE(isa_arm);
