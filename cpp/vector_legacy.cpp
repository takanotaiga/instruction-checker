#include "registry.hpp"
#include <cstdint>
#include <cstring>
#include <cmath>
#include <iterator>
#include <cstdio>
#ifdef __x86_64__
#include <cpuid.h>
#endif
namespace vector_legacy {
using std::size_t;
#ifdef __x86_64__
struct Test {
  const char *name;
  unsigned char (*run)();
};
struct alignas(64) Area {
  uint8_t bytes[512];
};
static volatile double first = 8, second = 2;
static volatile int16_t integer = 2;
static bool close_to(double got, double want) {
  if (got == want)
    return true;
  if (std::isfinite(got) && std::abs(got - want) < 1e-13)
    return true;
  std::fprintf(stderr, "expected %.17g, observed %.17g", want, got);
  return false;
}
static bool cpuid(unsigned bit) {
  unsigned a, b, c, d;
  return __get_cpuid(1, &a, &b, &c, &d) && (c & (1U << bit));
}
#define FP(id, ...) {"fp.x86_64." #id, []() -> unsigned char { __VA_ARGS__ }},
#define SIMD(id, ...) {"simd.x86_64." #id, []() -> unsigned char { __VA_ARGS__ }},
#define VALUE(id, code, a, b, expect)                                                                        \
  FP(id.f64.value, double x = a, y = b, out;                                                                 \
     asm volatile(code "\n\tfstpl %0" : "=m"(out) : "m"(x), "m"(y) : "st", "st(1)", "memory", "cc", "eax");  \
     return close_to(out, expect) ? 0 : 10;)
#define ONE(op, x, expect) VALUE(op, "fldl %1; " #op, x, 0, expect)
#define CONSTANT(op, expect) VALUE(op, #op, 0, 0, expect)
#define TWO(op, expect) VALUE(op, "fldl %1; fldl %2; " #op, first, second, expect)
#define MEMORY(op, expect) VALUE(op, "fldl %1; " #op "l %2", first, second, expect)
#define INTEGER(op, expect)                                                                                  \
  FP(op.i16.value, double x = first, out; int16_t n = integer;                                               \
     asm volatile("fldl %1; " #op "s %2; fstpl %0" : "=m"(out) : "m"(x), "m"(n) : "st");                     \
     return close_to(out, expect) ? 0 : 10;)
#define CMOV(op, init) VALUE(op, "fldl %1; fldl %2; " init "; " #op " %%st(1),%%st", first, second, 8)
#define COMPARE(op, cmd, bits)                                                                               \
  FP(op.f64.less, double x = first, y = second; uint16_t status;                                             \
     asm volatile("fldl %1; fldl %2; " cmd "; fnstsw %%ax" : "=a"(status) : "m"(x), "m"(y) : "st", "st(1)"); \
     return (status & 0x4500) == bits ? 0 : 10;)
#define COMI(op)                                                                                             \
  FP(op.f64.less, double x = first, y = second; unsigned char below;                                         \
     asm volatile("fldl %1; fldl %2; " #op " %%st(1),%%st; setb %0" : "=qm"(below) : "m"(x), "m"(y) : "st",  \
                  "st(1)", "cc");                                                                            \
     return below ? 0 : 10;)
#define CW(op, code)                                                                                         \
  FP(op.control.roundtrip, uint16_t cw = 0x077f, out;                                                        \
     asm volatile(code "; fnstcw %0" : "=m"(out) : "m"(cw) : "memory"); return out == 0x077f ? 0 : 10;)
#define FX_SAVE(op)                                                                                          \
  FP(op.state.capture, Area a{}; asm volatile("fld1; " #op " %0" : "=m"(a)::"st", "memory");                 \
     return a.bytes[0] == 0x7f && a.bytes[1] == 3 && a.bytes[4] == 0x80 ? 0 : 10;)
#define FX_RESTORE(op, save)                                                                                 \
  FP(op.state.restore, Area a{}; double out;                                                                 \
     asm volatile("fld1; " #save " %0; fninit; " #op " %0; fstpl %1" : "=m"(a), "=m"(out)::"st", "memory");  \
     return out == 1 ? 0 : 10;)
// clang-format off
const Test tests[]={
 CONSTANT(fld1,1) CONSTANT(fldz,0) CONSTANT(fldpi,3.141592653589793)
 CONSTANT(fldl2e,1.4426950408889634) CONSTANT(fldl2t,3.321928094887362)
 CONSTANT(fldlg2,0.3010299956639812) CONSTANT(fldln2,0.6931471805599453)
 VALUE(fld,"fldl %1",first,0,8)
 VALUE(fst,"fldl %1; fldl %2; fst %%st(1); fstp %%st(0)",first,second,2)
 VALUE(fstp,"fldl %1; fldl %2; fstp %%st(0)",first,second,8)
 TWO(fxch,8)
 ONE(fabs,-first,8) ONE(fchs,first,-8) ONE(fsqrt,first*second,4)
 ONE(fsin,0.5,0.479425538604203) ONE(fcos,0.5,0.8775825618903728)
 ONE(fsincos,0.5,0.8775825618903728)
 VALUE(fptan,"fldl %1; fptan; fstp %%st(0)",0.5,0,0.5463024898437905)
 VALUE(fpatan,"fldl %1; fldl %2; fpatan",1,1,0.7853981633974483)
 ONE(f2xm1,0.5,0.41421356237309505)
 ONE(frndint,2.5,2)
 ONE(fxtract,12.,1.5)
 TWO(fyl2x,8)
 VALUE(fyl2xp1,"fldl %1; fldl %2; fyl2xp1",1,0.25,0.32192809488736235)
 VALUE(fscale,"fldl %1; fldl %2; fscale",second,first,32)
 VALUE(fprem,"fldl %1; fldl %2; fprem",4,7,3)
 VALUE(fprem1,"fldl %1; fldl %2; fprem1",4,7,-1)
 MEMORY(fadd,10) MEMORY(fsub,6) MEMORY(fsubr,-6) MEMORY(fmul,16) MEMORY(fdiv,4) MEMORY(fdivr,0.25)
 TWO(faddp,10) TWO(fsubp,-6) TWO(fsubrp,6) TWO(fmulp,16) TWO(fdivp,0.25) TWO(fdivrp,4)
 INTEGER(fiadd,10) INTEGER(fisub,6) INTEGER(fisubr,-6) INTEGER(fimul,16) INTEGER(fidiv,4) INTEGER(fidivr,0.25)
 FP(fild.i16.value,int16_t n=integer;double out;asm volatile("filds %1; fstpl %0":"=m"(out):"m"(n):"st");return out==2?0:10;)
 FP(fist.i16.round,double x=3.75;int16_t out;asm volatile("fldl %1; fists %0":"=m"(out):"m"(x):"st");return out==4?0:10;)
 FP(fistp.i32.round,double x=-3.75;int out;asm volatile("fldl %1; fistpl %0":"=m"(out):"m"(x):"st");return out==-4?0:10;)
 FP(fisttp.i32.truncate,if(!cpuid(0))return 13;double x=-3.75;int out;asm volatile("fldl %1; fisttpl %0":"=m"(out):"m"(x):"st");return out==-3?0:10;)
 FP(fbld.bcd.negative,uint8_t b[10]{0x42,0x13,0,0,0,0,0,0,0,0x80};double out;asm volatile("fbld %1; fstpl %0":"=m"(out):"m"(b):"st");return out==-1342?0:10;)
 FP(fbstp.bcd.positive,uint8_t b[10]{};double x=1342;asm volatile("fldl %1; fbstp %0":"=m"(b):"m"(x):"st");return b[0]==0x42&&b[1]==0x13&&!b[9]?0:10;)
 CMOV(fcmovb,"stc") CMOV(fcmovnb,"clc") CMOV(fcmove,"cmp %%eax,%%eax")
 CMOV(fcmovne,"mov $1,%%eax; test %%eax,%%eax")
 CMOV(fcmovbe,"stc") CMOV(fcmovnbe,"mov $1,%%eax; test %%eax,%%eax")
 CMOV(fcmovu,"cmp %%eax,%%eax") CMOV(fcmovnu,"mov $1,%%eax; test %%eax,%%eax")
 COMPARE(fcom,"fcom %%st(1)",0x100) COMPARE(fcomp,"fcomp %%st(1)",0x100)
 COMPARE(fcompp,"fcompp",0x100) COMPARE(fucom,"fucom %%st(1)",0x100)
 COMPARE(fucomp,"fucomp %%st(1)",0x100) COMPARE(fucompp,"fucompp",0x100)
 COMPARE(ftst,"ftst",0) COMPARE(fxam,"fxam",0x400)
 COMI(fcomi) COMI(fcomip) COMI(fucomi) COMI(fucomip)
 FP(ficom.i16.less,int16_t n=integer;uint16_t s;asm volatile("fld1; ficoms %1; fnstsw %%ax":"=a"(s):"m"(n):"st");return (s&0x4500)==0x100?0:10;)
 FP(ficomp.i16.less,int16_t n=integer;uint16_t s;asm volatile("fld1; ficomps %1; fnstsw %%ax":"=a"(s):"m"(n):"st");return (s&0x4500)==0x100?0:10;)
 FP(fincstp.stack.top,uint16_t s;asm volatile("fincstp; fnstsw %%ax":"=a"(s));return (s&0x3800)==0x800?0:10;)
 FP(fdecstp.stack.top,uint16_t s;asm volatile("fdecstp; fnstsw %%ax":"=a"(s));return (s&0x3800)==0x3800?0:10;)
 FP(ffree.stack.tag,Area a;asm volatile("fld1; ffree %%st(0); fxsave64 %0":"=m"(a)::"st");return a.bytes[4]==0?0:10;)
 FP(fnstsw.status.zero,uint16_t s;asm volatile("fldz; ftst; fnstsw %%ax":"=a"(s)::"st");return (s&0x4500)==0x4000?0:10;)
 FP(fnclex.status.invalid,uint16_t s;asm volatile("fldz; fldz; fdivp; fnclex; fnstsw %%ax":"=a"(s)::"st","st(1)");return (s&0x3f)==0?0:10;)
 FP(fninit.control.default_value,uint16_t c;asm volatile("fld1; fninit; fnstcw %0":"=m"(c)::"st");return c==0x37f?0:10;)
 CW(fldcw,"fldcw %1") CW(fnstcw,"fldcw %1")
 VALUE(fnop,"fldl %1; fnop",first,0,8)
 VALUE(fwait,"fldl %1; fwait",first,0,8)
 FP(fnstenv.state.capture,Area a{};asm volatile("fld1; fnstenv %0":"=m"(a)::"st");return (a.bytes[5]&0x38)==0x38?0:10;)
 FP(fldenv.state.restore,Area a{};uint16_t s;asm volatile("fld1; fnstenv %0; fninit; fldenv %0; fnstsw %%ax":"=m"(a),"=a"(s)::"st");return (s&0x3800)==0x3800?0:10;)
 FP(fnsave.state.capture,Area a{};uint16_t s;asm volatile("fld1; fnsave %0; fnstsw %%ax":"=m"(a),"=a"(s)::"st");return (s&0x3800)==0&&(a.bytes[5]&0x38)==0x38?0:10;)
 FP(frstor.state.restore,Area a{};double x;asm volatile("fld1; fnsave %0; frstor %0; fstpl %1":"=m"(a),"=m"(x)::"st");return x==1?0:10;)
 FX_SAVE(fxsave) FX_SAVE(fxsave64) FX_RESTORE(fxrstor,fxsave) FX_RESTORE(fxrstor64,fxsave64)
#include "vector_mmx.inc"
};
// clang-format on
size_t count() { return std::size(tests); }
const char *name(size_t i) { return tests[i].name; }
unsigned char run(size_t i) {
  Area old;
  asm volatile("fxsave64 %0; fninit" : "=m"(old)::"memory");
  auto rc = tests[i].run();
  asm volatile("fxrstor64 %0" ::"m"(old)
               : "memory", "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9",
                 "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15");
  return rc;
}
#else
size_t count() { return 0; }
const char *name(size_t) { return nullptr; }
unsigned char run(size_t) { return 2; }
#endif
} // namespace vector_legacy
EXPORT_SUITE(vector_legacy);
