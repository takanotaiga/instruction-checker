#include "registry.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <limits>
#ifdef __x86_64__
#include <cpuid.h>
#endif

namespace vector_extra {
using std::size_t;
#ifdef __x86_64__
namespace {
enum class Cap {
  mmx,
  sse,
  sse2,
  sse3,
  sse41,
  sse42,
  avx,
  avx41,
  avx42,
  avx512f,
  avx512dq,
  avx512bw
};
static bool available(Cap cap) {
  unsigned a, b, c, d;
  if (!__get_cpuid_count(1, 0, &a, &b, &c, &d))
    return false;
  switch (cap) {
  case Cap::mmx:
    return (d & (1u << 23)) && (d & (1u << 25));
  case Cap::sse:
    return d & (1u << 25);
  case Cap::sse2:
    return d & (1u << 26);
  case Cap::sse3:
    return c & 1;
  case Cap::sse41:
    return c & (1u << 19);
  case Cap::sse42:
    return c & (1u << 20);
  default:
    break;
  }
  if (!(c & (1u << 27)) || !(c & (1u << 28)))
    return false;
  unsigned lo, hi;
  asm volatile("xgetbv" : "=a"(lo), "=d"(hi) : "c"(0));
  if ((lo & 6) != 6)
    return false;
  if (cap == Cap::avx)
    return true;
  if (cap == Cap::avx41)
    return c & (1u << 19);
  if (cap == Cap::avx42)
    return c & (1u << 20);
  if ((lo & 0xe6) != 0xe6 || !__get_cpuid_count(7, 0, &a, &b, &c, &d) ||
      !(b & (1u << 16)))
    return false;
  if (cap == Cap::avx512dq)
    return b & (1u << 17);
  return cap == Cap::avx512f || (b & (1u << 30));
}
using Bytes = std::array<unsigned char, 64>;
struct alignas(64) Sample {
  Bytes x{}, mask{}, out{}, expected{};
  explicit Sample(bool edge) {
    for (unsigned i = 0; i < 64; ++i) {
      x[i] =
          edge ? (i % 3 ? 0xff : 0) : static_cast<unsigned char>(i * 57 + 21);
      mask[i] = i % 2 ? 0x80 : 0x7f;
    }
  }
  bool check() const {
    for (unsigned i = 0; i < 64; ++i) {
      if (out[i] != expected[i]) {
        std::fprintf(stderr, "byte %u expected=0x%02x actual=0x%02x\n", i,
                     unsigned(expected[i]), unsigned(out[i]));
        return false;
      }
    }
    return true;
  }
};
struct Test {
  const char *name;
  Cap cap;
  bool edge;
  bool (*test)(Sample &);
};
#define ROW(op, form, cap, ...)                                                \
  {"simd.x86_64." #op "." #form ".pattern", Cap::cap, false,                   \
   [](Sample &v) { __VA_ARGS__ }},                                             \
      {"simd.x86_64." #op "." #form ".boundary", Cap::cap, true,               \
       [](Sample &v) { __VA_ARGS__ }},
#define EXEC(code)                                                             \
  asm volatile(code : "+m"(v.out) : "m"(v.x) : "xmm0", "xmm1", "memory")
#define COPY(op, cap, n, code)                                                 \
  ROW(op, memory, cap, EXEC(code);                                             \
      std::memcpy(v.expected.data(), v.x.data(), n); return v.check();)
#define TRANSFER(op, cap) COPY(op, cap, 16, #op " %1,%%xmm0; " #op " %%xmm0,%0")
#define NONTEMP(op, cap)                                                       \
  COPY(op, cap, 16, "movdqu %1,%%xmm0; " #op " %%xmm0,%0; sfence")
#define STREAM_LOAD(op, cap)                                                   \
  COPY(op, cap, 16, #op " %1,%%xmm0; movdqu %%xmm0,%0")
#define HIGH_HALF(op, cap)                                                     \
  ROW(op, xmm_store, cap, EXEC("movdqu %1,%%xmm0; " #op " %%xmm0,%0");         \
      std::memcpy(v.expected.data(), v.x.data() + 8, 8); return v.check();)
#define MASK_STORE(op, cap)                                                    \
  ROW(op, byte_mask, cap,                                                      \
      asm volatile("movdqu %1,%%xmm0; movdqu %2,%%xmm1; " #op                  \
                   " %%xmm1,%%xmm0; sfence" : "+m"(v.out) : "m"(v.x),          \
                   "m"(v.mask), "D"(v.out.data()) : "xmm0", "xmm1", "memory"); \
      for (unsigned i = 1; i < 16; i += 2) v.expected[i] = v.x[i];             \
      return v.check();)
#define MOVEMASK(op, cap, n)                                                   \
  ROW(op, sign_bits, cap, unsigned observed;                                   \
      asm volatile("movdqu %1,%%xmm0; " #op                                    \
                   " %%xmm0,%0" : "=r"(observed) : "m"(v.x) : "xmm0");         \
      unsigned expected = 0; for (unsigned i = 0; i < 16 / n; ++i) expected |= \
                             unsigned(v.x[n * i + n - 1] >> 7) << i;           \
      if (observed != expected) std::fprintf(                                  \
          stderr, "expected=%x observed=%x\n", expected, observed);            \
      return observed == expected;)
#define DUP(op, cap, n, offset)                                                \
  ROW(op, xmm_duplicate, cap, EXEC(#op " %1,%%xmm0; movdqu %%xmm0,%0");        \
      for (unsigned i = 0; i < 16; i += n)                                     \
          std::memcpy(v.expected.data() + i,                                   \
                      v.x.data() + (i / (2 * n)) * (2 * n) + offset, n);       \
      return v.check();)
// Immediate 0 selects unsigned byte equal-any and the least-significant
// matching index (I) or compact result bits (M). Verify all output bytes.
#define STRING_CHECK(op, cap, kind, store)                                     \
  ROW(                                                                         \
      op, kind, cap, bool edge = v.x[0] == 0; v.x = {1, 2, 3, 0};              \
      v.mask = {5, 6, 2, 7, 3, 0}; if (edge) {                                 \
        v.mask[2] = 9;                                                         \
        v.mask[4] = 8;                                                         \
      } asm volatile("movdqu %1,%%xmm1; movdqu %2,%%xmm2; " #op                \
                     " $0,%%xmm2,%%xmm1; " store : "+m"(v.out) : "m"(v.x),     \
                     "m"(v.mask), "a"(3), "d"(5) : "xmm0", "xmm1", "xmm2",     \
                     "rcx", "cc", "memory");                                   \
      v.expected[0] = kind ? (edge ? 0 : 20) : (edge ? 16 : 2);                \
      return v.check();)
#define INDEX(op, cap) STRING_CHECK(op, cap, 0, "movl %%ecx,%0")
#define BITMASK(op, cap) STRING_CHECK(op, cap, 1, "movdqu %%xmm0,%0")
// clang-format off
// K register clobbers require an AVX-512 target on GCC. Run the gate
// before entering any of these functions, including their prologues.
#define WIDE_FN [](Sample& v) __attribute__((target("avx512f"),noinline))
#define WIDE_ROW(op,form,cap,...) \
 {"simd.x86_64." #op "." #form ".pattern",Cap::cap,false,WIDE_FN {__VA_ARGS__}},\
 {"simd.x86_64." #op "." #form ".boundary",Cap::cap,true,WIDE_FN {__VA_ARGS__}},
#define ZMOVE(op,cap) WIDE_ROW(op,zmm,cap,asm volatile(#op " %1,%%zmm0; " #op " %%zmm0,%0" : "=m"(v.out):"m"(v.x):"zmm0","memory");return v.out==v.x;)
#define KOP(op,s,T,cap,code,result) WIDE_ROW(op,mask,cap, \
 T a,b,r;std::memcpy(&a,v.x.data(),sizeof(T));std::memcpy(&b,v.mask.data(),sizeof(T)); \
 asm volatile("kmov" #s " %1,%%k1; kmov" #s " %2,%%k2; " #op " " code "; kmov" #s " %%k3,%0" \
  : "=m"(r):"m"(a),"m"(b):"k1","k2","k3","memory"); \
 return compare_mask(r,T(result));)
#define KTEST(op,s,T,cap,expect_z,expect_c) WIDE_ROW(op,flags,cap, \
 T a,b; unsigned char zero,carry;std::memcpy(&a,v.x.data(),sizeof(T));std::memcpy(&b,v.mask.data(),sizeof(T)); \
 if(!v.x[0]){a=0;b=0;} \
 asm volatile("kmov" #s " %2,%%k1; kmov" #s " %3,%%k2; " #op " %%k2,%%k1; setz %0; setc %1" \
  : "=q"(zero),"=q"(carry):"m"(a),"m"(b):"k1","k2","cc","memory"); \
 return compare_mask(unsigned(zero)*2+carry, unsigned(expect_z)*2+unsigned(expect_c));)
#define KSET(s,T,cap,add_cap) \
 KOP(kmov##s,s,T,cap,"%%k1,%%k3",a) \
 KOP(knot##s,s,T,cap,"%%k1,%%k3",~a) \
 KOP(kadd##s,s,T,add_cap,"%%k2,%%k1,%%k3",a+b) \
 KOP(kand##s,s,T,cap,"%%k2,%%k1,%%k3",a&b) \
 KOP(kandn##s,s,T,cap,"%%k2,%%k1,%%k3",~a&b) \
 KOP(kor##s,s,T,cap,"%%k2,%%k1,%%k3",a|b) \
 KOP(kxor##s,s,T,cap,"%%k2,%%k1,%%k3",a^b) \
 KOP(kxnor##s,s,T,cap,"%%k2,%%k1,%%k3",~(a^b)) \
 KOP(kshiftl##s,s,T,cap,"$3,%%k1,%%k3",a<<3) \
 KOP(kshiftr##s,s,T,cap,"$3,%%k1,%%k3",a>>3) \
 KTEST(ktest##s,s,T,add_cap,(a&b)==0,(~a&b)==0) \
 KTEST(kortest##s,s,T,cap,(a|b)==0,T(a|b)==T(-1))
static bool compare_mask(std::uint64_t actual,std::uint64_t expected){
 if(actual==expected)return true;
 std::fprintf(stderr,"mask expected=0x%llx actual=0x%llx\n",(unsigned long long)expected,(unsigned long long)actual);
 return false;
}
#define MASK_CAST(s,bytes,k,T,cap) \
 WIDE_ROW(vpmov##s##2m,zmm_sign,cap,T result{};std::uint64_t expected=0; \
 asm volatile("vmovdqu64 %1,%%zmm0; vpmov" #s "2m %%zmm0,%%k1; kmov" #k " %%k1,%0" \
 : "=m"(result):"m"(v.x):"zmm0","k1","memory"); \
 for(unsigned i=0;i<64/bytes;++i)expected|=std::uint64_t(v.x[(i+1)*bytes-1]>>7)<<i; \
 return compare_mask(result,expected);) \
 WIDE_ROW(vpmovm2##s,zmm_expand,cap,T src;std::memcpy(&src,v.x.data(),sizeof(T)); \
 asm volatile("kmov" #k " %1,%%k1; vpmovm2" #s " %%k1,%%zmm0; vmovdqu64 %%zmm0,%0" \
 : "=m"(v.out):"m"(src):"zmm0","k1","memory"); \
 for(unsigned i=0;i<64;++i)v.expected[i]=((src>>(i/bytes))&1)?255:0;return v.check();)
enum class Narrow { truncate, signed_sat, unsigned_sat };
template<class Input,class Output,Narrow mode>
bool narrowed(Sample& v){
  for(unsigned i=0;i<64/sizeof(Input);i++){
    Input x;
    std::memcpy(&x,v.x.data()+sizeof(Input)*i,sizeof(x));
    Output y=static_cast<Output>(x);
    if constexpr(mode!=Narrow::truncate){
      if(x>std::numeric_limits<Output>::max())y=std::numeric_limits<Output>::max();
      if(x<std::numeric_limits<Output>::min())y=std::numeric_limits<Output>::min();
    }
    std::memcpy(v.expected.data()+sizeof(Output)*i,&y,sizeof(y));
  }
  return v.check();
}
#define NARROW(op,from,to,mode,cap) WIDE_ROW(op,zmm_store,cap, \
 asm volatile("vmovdqu64 %1,%%zmm0; " #op " %%zmm0,%0" : "+m"(v.out):"m"(v.x):"zmm0","memory"); \
 return narrowed<from,to,Narrow::mode>(v);)
#define NARROW_SET(s,from,to,cap) \
 NARROW(vpmov##s,std::uint##from##_t,std::uint##to##_t,truncate,cap) \
 NARROW(vpmovs##s,std::int##from##_t,std::int##to##_t,signed_sat,cap) \
 NARROW(vpmovus##s,std::uint##from##_t,std::uint##to##_t,unsigned_sat,cap)

const Test cases[]={
  ZMOVE(vmovdqa32,avx512f)
  ZMOVE(vmovdqa64,avx512f)
  ZMOVE(vmovdqu32,avx512f)
  ZMOVE(vmovdqu64,avx512f)
  ZMOVE(vmovdqu8,avx512bw)
  ZMOVE(vmovdqu16,avx512bw)
  KSET(b,std::uint8_t,avx512dq,avx512dq)
  KSET(w,std::uint16_t,avx512f,avx512dq)
  KSET(d,std::uint32_t,avx512bw,avx512bw)
  KSET(q,std::uint64_t,avx512bw,avx512bw)
  KOP(kunpckbw,w,std::uint16_t,avx512f,"%%k2,%%k1,%%k3",(a<<8)|(b&0xff))
  KOP(kunpckwd,d,std::uint32_t,avx512bw,"%%k2,%%k1,%%k3",(a<<16)|(b&0xffff))
  KOP(kunpckdq,q,std::uint64_t,avx512bw,"%%k2,%%k1,%%k3",(a<<32)|(b&0xffffffff))
  MASK_CAST(b,1,q,std::uint64_t,avx512bw)
  MASK_CAST(w,2,d,std::uint32_t,avx512bw)
  MASK_CAST(d,4,w,std::uint16_t,avx512dq)
  MASK_CAST(q,8,b,std::uint8_t,avx512dq)
  NARROW_SET(qd,64,32,avx512f)
  NARROW_SET(qw,64,16,avx512f)
  NARROW_SET(qb,64,8,avx512f)
  NARROW_SET(dw,32,16,avx512f)
  NARROW_SET(db,32,8,avx512f)
  NARROW_SET(wb,16,8,avx512bw)

  TRANSFER(movaps,sse)
  TRANSFER(movups,sse)
  TRANSFER(movapd,sse2)
  TRANSFER(movupd,sse2)
  TRANSFER(movdqa,sse2)
  TRANSFER(movdqu,sse2)
  TRANSFER(vmovaps,avx)
  TRANSFER(vmovups,avx)
  TRANSFER(vmovapd,avx)
  TRANSFER(vmovupd,avx)
  TRANSFER(vmovdqa,avx)
  TRANSFER(vmovdqu,avx)
  COPY(movd,sse2,4,"movd %1,%%xmm0; movdqu %%xmm0,%0")
  COPY(movq,sse2,8,"movq %1,%%xmm0; movdqu %%xmm0,%0")
  COPY(vmovd,avx,4,"vmovd %1,%%xmm0; vmovdqu %%xmm0,%0")
  COPY(vmovq,avx,8,"vmovq %1,%%xmm0; vmovdqu %%xmm0,%0")
  COPY(movlps,sse,8,"movups %1,%%xmm0; movlps %%xmm0,%0")
  COPY(movlpd,sse2,8,"movupd %1,%%xmm0; movlpd %%xmm0,%0")
  COPY(vmovlps,avx,8,"vmovups %1,%%xmm0; vmovlps %%xmm0,%0")
  COPY(vmovlpd,avx,8,"vmovupd %1,%%xmm0; vmovlpd %%xmm0,%0")
  HIGH_HALF(movhps,sse)
  HIGH_HALF(movhpd,sse2)
  HIGH_HALF(vmovhps,avx)
  HIGH_HALF(vmovhpd,avx)
  ROW(movhlps,lanes,sse,EXEC("xorps %%xmm0,%%xmm0; movups %1,%%xmm1; movhlps %%xmm1,%%xmm0; movups %%xmm0,%0");std::memcpy(v.expected.data(),v.x.data()+8,8);return v.check();)
  ROW(movlhps,lanes,sse,EXEC("xorps %%xmm0,%%xmm0; movups %1,%%xmm1; movlhps %%xmm1,%%xmm0; movups %%xmm0,%0");std::memcpy(v.expected.data()+8,v.x.data(),8);return v.check();)
  ROW(vmovhlps,lanes,avx,EXEC("vxorps %%xmm0,%%xmm0,%%xmm0; vmovups %1,%%xmm1; vmovhlps %%xmm1,%%xmm0,%%xmm0; vmovups %%xmm0,%0");std::memcpy(v.expected.data(),v.x.data()+8,8);return v.check();)
  ROW(vmovlhps,lanes,avx,EXEC("vxorps %%xmm0,%%xmm0,%%xmm0; vmovups %1,%%xmm1; vmovlhps %%xmm1,%%xmm0,%%xmm0; vmovups %%xmm0,%0");std::memcpy(v.expected.data()+8,v.x.data(),8);return v.check();)
  NONTEMP(movntdq,sse2)
  NONTEMP(movntpd,sse2)
  NONTEMP(movntps,sse)
  NONTEMP(vmovntdq,avx)
  NONTEMP(vmovntpd,avx)
  NONTEMP(vmovntps,avx)
  ROW(movnti,memory,sse2,std::uint64_t x;std::memcpy(&x,v.x.data(),8);asm volatile("movnti %1,%0; sfence":"+m"(v.out):"r"(x):"memory");std::memcpy(v.expected.data(),v.x.data(),8);return v.check();)
  STREAM_LOAD(movntdqa,sse41)
  STREAM_LOAD(vmovntdqa,avx41)
  STREAM_LOAD(lddqu,sse3)
  STREAM_LOAD(vlddqu,avx)
  DUP(movddup,sse3,8,0)
  DUP(movshdup,sse3,4,4)
  DUP(movsldup,sse3,4,0)
  DUP(vmovddup,avx,8,0)
  DUP(vmovshdup,avx,4,4)
  DUP(vmovsldup,avx,4,0)
  MASK_STORE(maskmovdqu,sse2)
  MASK_STORE(vmaskmovdqu,avx)
  MOVEMASK(movmskps,sse,4)
  MOVEMASK(movmskpd,sse2,8)
  MOVEMASK(pmovmskb,sse2,1)
  MOVEMASK(vmovmskps,avx,4)
  MOVEMASK(vmovmskpd,avx,8)
  MOVEMASK(vpmovmskb,avx,1)
  INDEX(pcmpistri,sse42)
  INDEX(pcmpestri,sse42)
  BITMASK(pcmpistrm,sse42)
  BITMASK(pcmpestrm,sse42)
  INDEX(vpcmpistri,avx42)
  INDEX(vpcmpestri,avx42)
  BITMASK(vpcmpistrm,avx42)
  BITMASK(vpcmpestrm,avx42)
  ROW(movdq2q,xmm_mmx,sse2,
    asm volatile("movdqu %1,%%xmm0; movdq2q %%xmm0,%%mm0; movq %%mm0,%0; emms":"+m"(v.out):"m"(v.x):"xmm0","mm0","memory");
    std::memcpy(v.expected.data(),v.x.data(),8);return v.check();)
  ROW(movq2dq,mmx_xmm,sse2,
    asm volatile("movq %1,%%mm0; movq2dq %%mm0,%%xmm0; movdqu %%xmm0,%0; emms":"+m"(v.out):"m"(v.x):"xmm0","mm0","memory");
    std::memcpy(v.expected.data(),v.x.data(),8);return v.check();)
  ROW(maskmovq,byte_mask,mmx,
    asm volatile("movq %1,%%mm0; movq %2,%%mm1; maskmovq %%mm1,%%mm0; sfence; emms":"+m"(v.out):"m"(v.x),"m"(v.mask),"D"(v.out.data()):"mm0","mm1","memory");
    for(unsigned i=1;i<8;i+=2)v.expected[i]=v.x[i];return v.check();)
  ROW(pshufw,mmx_reverse,mmx,
    asm volatile("pshufw $0x1b,%1,%%mm0; movq %%mm0,%0; emms":"+m"(v.out):"m"(v.x):"mm0","memory");
    for(unsigned i=0;i<4;++i)std::memcpy(v.expected.data()+2*i,v.x.data()+6-2*i,2);return v.check();)
};
// clang-format on
#undef WIDE_FN
#undef WIDE_ROW
#undef ZMOVE
#undef KOP
#undef KTEST
#undef KSET
#undef MASK_CAST
#undef NARROW
#undef NARROW_SET
#undef ROW
#undef EXEC
#undef TRANSFER
#undef COPY
#undef NONTEMP
#undef HIGH_HALF
#undef STREAM_LOAD
#undef MASK_STORE
#undef MOVEMASK
#undef DUP
#undef STRING_CHECK
#undef INDEX
#undef BITMASK
} // namespace
size_t count() { return std::size(cases); }
const char *name(size_t i) { return i < count() ? cases[i].name : nullptr; }
unsigned char run(size_t i) {
  if (i >= count())
    return 2;
  auto &t = cases[i];
  if (!available(t.cap))
    return 13;
  Sample v(t.edge);
  return t.test(v) ? 0 : 10;
}
#else
size_t count() { return 0; }
const char *name(size_t) { return nullptr; }
unsigned char run(size_t) { return 2; }
#endif
} // namespace vector_extra
EXPORT_SUITE(vector_extra);
