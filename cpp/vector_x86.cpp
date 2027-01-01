#include "registry.hpp"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <bit>
#include <array>
#include <limits>
#include <iterator>
#include <cmath>
#include <algorithm>
#ifdef __x86_64__
#include <cpuid.h>
#endif
namespace vector_x86 {
using std::size_t;
#ifdef __x86_64__
namespace {
enum class Cap { sse,sse2,sse3,ssse3,sse41,sse42,avx,avx2,fma,f16c,avx512f,avx512bw,avx512dq,avx512cd };
bool available(Cap f){
  unsigned a,b,c,d;
  if(!__get_cpuid_count(1,0,&a,&b,&c,&d))return false;
  switch(f) {
    case Cap::sse:return d&(1u<<25);
    case Cap::sse2:return d&(1u<<26);
    case Cap::sse3:return c&1;
    case Cap::ssse3:return c&(1u<<9);
    case Cap::sse41:return c&(1u<<19);
    case Cap::sse42:return c&(1u<<20);
    default:break;
  }
  if(!(c&(1u<<27))||!(c&(1u<<28)))return false;
  unsigned lo,hi;
  asm volatile("xgetbv":"=a"(lo),"=d"(hi):"c"(0));
  if((lo&6)!=6)return false;
  if(f==Cap::avx)return true;
  if(f==Cap::fma)return c&(1u<<12);
  if(f==Cap::f16c)return c&(1u<<29);
  if(!__get_cpuid_count(7,0,&a,&b,&c,&d))return false;
  if(f==Cap::avx2)return b&(1u<<5);
  if((lo&0xe6)!=0xe6||!(b&(1u<<16)))return false;
  if(f==Cap::avx512cd)return b&(1u<<28);
  if(f==Cap::avx512bw)return b&(1u<<30);
  if(f==Cap::avx512dq)return b&(1u<<17);
  return true;
}
struct Env {
  uint32_t old;
  Env(){ uint32_t clean=0x1f80;asm volatile("stmxcsr %0\n\tldmxcsr %1":"=m"(old):"m"(clean):"memory"); }
  ~Env(){ asm volatile("ldmxcsr %0"::"m"(old):"memory"); }
};
struct alignas(64) Vec {
  uint8_t data[64]{};
  template<class T> T get(unsigned i)const {
    T x; std::memcpy(&x,data+sizeof(T)*i,sizeof x);return x;
  }
  template<class T> void set(unsigned i,T x){std::memcpy(data+sizeof(T)*i,&x,sizeof x);}
  bool matches(const Vec& expected,unsigned n) const {
    for(unsigned i=0;i<n;++i)if(data[i]!=expected.data[i]){
      std::fprintf(stderr,"byte %u expected 0x%02x got 0x%02x",i,unsigned(expected.data[i]),unsigned(data[i]));
      return false;
    }
    return true;
  }
};
using u8=uint8_t;using u16=uint16_t;using u32=uint32_t;using u64=uint64_t;
using i8=int8_t;using i16=int16_t;using i32=int32_t;using i64=int64_t;
template<class T> T saturate(i64 x){
  return T(std::clamp<i64>(x,std::numeric_limits<T>::lowest(),std::numeric_limits<T>::max()));
}
struct Fixture {
  Vec a,b,c,r,w;
  explicit Fixture(unsigned edge){
    constexpr u8 boundary[]{0xff,0,0x80,0x7f,1,0xfe,0x55,0xaa,0,0,0,0x80,0xff,0xff,0xff,0x7f};
    for(unsigned i=0;i<64;i++){
      a.data[i]=edge?boundary[i%16]:u8(11+19*i);
      b.data[i]=edge?boundary[(i*3+5)%16]:u8(23+7*i);
      c.data[i]=u8(5+9*i);
    }
  }
  template<class T> void real(unsigned edge) {
    for(unsigned i=0;i<64/sizeof(T);i++){
      constexpr int scale[]={2,4,8,1};
      a.set<T>(i,edge?T(-4*(int(i)+1)):T(8+4*i));
      b.set<T>(i,T(scale[i%4]));
      c.set<T>(i,T(1+i%3));
    }
  }
};
struct Test {
  const char *ids[2];
  Cap cap;
  bool (*check)(unsigned);
};
#define TEST_ROW(id,feature,...) \
 {{#id ".pattern",#id ".boundary"},Cap::feature,+[](unsigned edge)->bool{Fixture v(edge); __VA_ARGS__}},
#define SIMD(op,form,cap,...) TEST_ROW(simd.x86_64.op.form,cap,__VA_ARGS__)
#define FP(op,form,cap,...) TEST_ROW(fp.x86_64.op.form,cap,__VA_ARGS__)
#define LOAD(reg,mov) mov " %[a], %%" reg "0\n\t" mov " %[b], %%" reg "1\n\t" mov " %[c], %%" reg "2\n\t"
#define EXEC(reg,mov,ins) \
 asm volatile(LOAD(reg,mov) ins "\n\t" mov " %%" reg "0,%[out]" \
 : [out]"=m"(v.r):[a]"m"(v.a),[b]"m"(v.b),[c]"m"(v.c):"xmm0","xmm1","xmm2","cc","memory")
#define X(ins) EXEC("xmm","movdqu",ins)
#define Y(ins) EXEC("ymm","vmovdqu",ins)
#define ZV(ins) EXEC("zmm","vmovdqu64",ins)
#define XS(op) X(#op " %%xmm1,%%xmm0")
#define XV(op) X(#op " %%xmm1,%%xmm0,%%xmm0")
#define YV(op) Y(#op " %%ymm1,%%ymm0,%%ymm0")
#define ZVV(op) ZV(#op " %%zmm1,%%zmm0,%%zmm0")
#define XU(op) X(#op " %%xmm0,%%xmm0")
#define YU(op) Y(#op " %%ymm0,%%ymm0")
#define ZU(op) ZV(#op " %%zmm0,%%zmm0")
#define LANES(n,T,...) \
 for(unsigned i=0;i<n/sizeof(T);++i){ \
 [[maybe_unused]] auto a=v.a.get<T>(i),b=v.b.get<T>(i),c=v.c.get<T>(i); \
 v.w.set<T>(i,static_cast<T>(__VA_ARGS__));}return v.r.matches(v.w,n);

constexpr Test tests[]={
#include "vector_x86/integer.inc"
#include "vector_x86/float.inc"
#include "vector_x86/extra.inc"
#include "vector_x86/wide.inc"
#include "vector_x86/wide_fp.inc"
};
}
size_t count(){return 2*std::size(tests);}
const char* name(size_t i){return i<count()?tests[i/2].ids[i%2]:nullptr;}
unsigned char run(size_t i){
  if(i>=count())return 2;
  const auto& t=tests[i/2];
  if(!available(t.cap))return 13;
  Env saved;
  return t.check(i%2)?0:10;
}
#else
size_t count(){return 0;}
const char* name(size_t){return nullptr;}
unsigned char run(size_t){return 2;}
#endif
}
EXPORT_SUITE(vector_x86);
