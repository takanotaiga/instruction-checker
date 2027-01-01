// Integer memory, ordering, CRC and CPU metadata instructions.
#include "registry.hpp"
#include <cstdint>
#include <iterator>
#include <limits>
#include <cstdio>
#include "simd.hpp"
#if defined(__x86_64__)
#include <cpuid.h>
#endif

namespace isa_system {
using std::size_t;
struct Test {const char* id; unsigned char (*run)();};
template<class T> uint32_t crc(T x,uint32_t polynomial){
 uint32_t state=0;
 for(unsigned i=0;i<8*sizeof(T);++i){
 bool odd=(state^x)&1; x>>=1;state=(state>>1)^(odd?polynomial:0);
 }
 return state;
}
static volatile uint64_t input=0x83f1a72e891ea6d3ULL;
#if defined(__aarch64__)
#if defined(__APPLE__)
#define FEATURE(key,flag) ic_simd::optional("hw.optional.arm.FEAT_" #key)
#else
#define FEATURE(key,flag) ((getauxval(AT_HWCAP) & HWCAP_##flag)!=0)
#endif
bool lor_enabled(){
#ifdef __APPLE__
 return ic_simd::optional("hw.optional.arm.FEAT_LOR");
#elif defined(HWCAP_CPUID)
 if(getauxval(AT_HWCAP)&HWCAP_CPUID){
 uint64_t id;
 asm volatile("mrs %0,id_aa64mmfr1_el1":"=r"(id));
 return ((id>>16)&15)==1;
 }
 return false;
#else
 return false;
#endif
}
#define ARM_ROW(op,form,condition,...) {"isa.arm64." #op "." #form "." #condition, []()->unsigned char{ __VA_ARGS__ }},
#define ARM_OK(...) return (__VA_ARGS__)?0:10;
#define LSE_GUARD if(!FEATURE(LSE,ATOMICS))return 13;
#define RCPC_GUARD if(!FEATURE(LRCPC,LRCPC))return 13;
#define RCPC2_GUARD if(!FEATURE(LRCPC2,ILRCPC))return 13;
#define LOR_GUARD if(!lor_enabled())return 13;
#if defined(__clang__)
#define ATTR_LSE __attribute__((target("lse"),noinline))
#define ATTR_RCPC __attribute__((target("rcpc"),noinline))
#define ATTR_RCPC2 __attribute__((target("rcpc-immo"),noinline))
#define ATTR_LOR __attribute__((target("lor"),noinline))
#define ATTR_CRC __attribute__((target("crc"),noinline))
#else
#define ATTR_LSE __attribute__((target("arch=armv8.1-a+lse"),noinline))
#define ATTR_RCPC __attribute__((target("arch=armv8.3-a+rcpc"),noinline))
#define ATTR_RCPC2 __attribute__((target("arch=armv8.4-a+rcpc"),noinline))
#define ATTR_LOR __attribute__((target("arch=armv8.1-a"),noinline))
#define ATTR_CRC __attribute__((target("arch=armv8-a+crc"),noinline))
#endif
// Keep the instruction in a separate function, after its OS capability gate.
#define LSE_RMW(op,type,reg,expr) \
 ARM_ROW(op,type,high_bit,LSE_GUARD return []() ATTR_LSE ->unsigned char { \
 using T=type; T cell=T(input),orig=cell;uint64_t delta=0x39,old; \
 asm volatile(#op " %" #reg "1, %" #reg "0, [%2]":"=&r"(old):"r"(delta),"r"(&cell):"memory"); \
 ARM_OK(old==orig && cell==T(expr)) }();)
#define LSE_WIDTHS(op,expr) \
 LSE_RMW(op,uint64_t,x,expr) LSE_RMW(op,uint32_t,w,expr) \
 LSE_RMW(op##b,uint8_t,w,expr) LSE_RMW(op##h,uint16_t,w,expr)
#define LSE_ORDERS(op,expr) \
 LSE_WIDTHS(op,expr) LSE_WIDTHS(op##a,expr) LSE_WIDTHS(op##l,expr) LSE_WIDTHS(op##al,expr)
#define CAS_CASE(op,type,reg,label,match) \
 ARM_ROW(op,type,label,LSE_GUARD return []() ATTR_LSE ->unsigned char { \
 using T=type;T cell=T(input),orig=cell;uint64_t old=uint64_t(orig)^(match?0:1),desired=0x42; \
 asm volatile(#op " %" #reg "0, %" #reg "1, [%2]":"+&r"(old):"r"(desired),"r"(&cell):"memory"); \
 ARM_OK(old==orig && cell==(match?T(desired):orig)) }();)
#define CAS_BOTH(op,type,reg) CAS_CASE(op,type,reg,match,true) CAS_CASE(op,type,reg,mismatch,false)
#define CAS_ALL(op) CAS_BOTH(op,uint64_t,x) CAS_BOTH(op,uint32_t,w) CAS_BOTH(op##b,uint8_t,w) CAS_BOTH(op##h,uint16_t,w)
#define CASP_CASE(op,type,reg,label,match) \
 ARM_ROW(op,type,label,LSE_GUARD return []() ATTR_LSE ->unsigned char{ \
 using T=type;alignas(16) T cell[2]={T(input),T(17)};uint64_t low=cell[0],high=match?17:18; \
 register uint64_t x0 asm("x0")=low,x1 asm("x1")=high,x2 asm("x2")=7,x3 asm("x3")=11; \
 asm volatile(#op " " #reg "0, " #reg "1, " #reg "2, " #reg "3, [%4]":"+&r"(x0),"+&r"(x1):"r"(x2),"r"(x3),"r"(cell):"memory"); \
 ARM_OK(x0==low && x1==17 && cell[0]==(match?7:low) && cell[1]==(match?11:17)) }();)
#define CASP_ALL(op) CASP_CASE(op,uint64_t,x,match,true) CASP_CASE(op,uint64_t,x,mismatch,false) \
 CASP_CASE(op,uint32_t,w,match,true) CASP_CASE(op,uint32_t,w,mismatch,false)
#define EXCLUSIVE(load,store,T,reg) \
 ARM_ROW(load,T,read,T cell=T(input);uint64_t old;asm volatile(#load " %" #reg "0,[%1]\n clrex":"=&r"(old):"r"(&cell):"memory");ARM_OK(old==cell)) \
 ARM_ROW(store,T,success,T cell=T(input);uint64_t old,desired=37;unsigned status;for(int i=0;i<1024;++i){ \
 asm volatile(#load " %" #reg "0,[%2]\n " #store " %w1,%" #reg "3,[%2]":"=&r"(old),"=&r"(status):"r"(&cell),"r"(desired):"memory"); \
 if(status==0){ARM_OK(cell==37 && old==T(input))}}return 10;) \
 ARM_ROW(store,T,cleared,T cell=T(input);uint64_t old,desired=37;unsigned status; \
 asm volatile(#load " %" #reg "0,[%2]\n clrex\n " #store " %w1,%" #reg "3,[%2]":"=&r"(old),"=&r"(status):"r"(&cell),"r"(desired):"memory");ARM_OK(status==1&&cell==T(input)))
#define PAIR(load,store,T,reg) \
 ARM_ROW(load,T,read,alignas(16) T a[]={T(input),7};uint64_t x,y; \
 asm volatile(#load " %" #reg "0,%" #reg "1,[%2]\n clrex":"=&r"(x),"=&r"(y):"r"(a):"memory");ARM_OK(x==a[0]&&y==a[1])) \
 ARM_ROW(store,T,success,alignas(16) T a[]={T(input),7};uint64_t x,y;unsigned status;for(int i=0;i<1024;++i){ \
 asm volatile(#load " %" #reg "0,%" #reg "1,[%3]\n " #store " %w2,%" #reg "1,%" #reg "0,[%3]":"=&r"(x),"=&r"(y),"=&r"(status):"r"(a):"memory");if(!status){ARM_OK(a[0]==7&&a[1]==T(input))}}return 10;)
#define ORDER_LOAD(op,T,reg,gate,attr,expected) \
 ARM_ROW(op,T,high_bit,gate return []() attr ->unsigned char { T a=T(input);uint64_t x;asm volatile(#op " %" #reg "0,[%1]":"=r"(x):"r"(&a):"memory");ARM_OK(x==uint64_t(expected)) }();)
#define ORDER_STORE(op,T,reg,gate,attr) \
 ARM_ROW(op,T,truncate,gate return []() attr ->unsigned char { T a{};uint64_t x=input;asm volatile(#op " %" #reg "0,[%1]"::"r"(x),"r"(&a):"memory");ARM_OK(a==T(x)) }();)
#define LOAD_SET(op,gate,attr) ORDER_LOAD(op,uint64_t,x,gate,attr,a) ORDER_LOAD(op,uint32_t,w,gate,attr,a) ORDER_LOAD(op##b,uint8_t,w,gate,attr,a) ORDER_LOAD(op##h,uint16_t,w,gate,attr,a)
#define STORE_SET(op,gate,attr) ORDER_STORE(op,uint64_t,x,gate,attr) ORDER_STORE(op,uint32_t,w,gate,attr) ORDER_STORE(op##b,uint8_t,w,gate,attr) ORDER_STORE(op##h,uint16_t,w,gate,attr)
#define CRC_CASE(op,T,reg,polynomial) \
 ARM_ROW(op,T,pattern,if(!FEATURE(CRC32,CRC32))return 13;return []() ATTR_CRC ->unsigned char {uint64_t data=input;unsigned out;asm volatile(#op " %w0,wzr,%" #reg "1":"=r"(out):"r"(data));ARM_OK(out==crc(T(data),polynomial)) }();)
const Test tests[]={
 LSE_ORDERS(ldadd,orig+delta)
 LSE_ORDERS(ldclr,orig&~delta)
 LSE_ORDERS(ldeor,orig^delta)
 LSE_ORDERS(ldset,orig|delta)
 LSE_ORDERS(ldsmax,delta)
 LSE_ORDERS(ldsmin,orig)
 LSE_ORDERS(ldumax,orig)
 LSE_ORDERS(ldumin,delta)
 LSE_ORDERS(swp,delta)
 CAS_ALL(cas) CAS_ALL(casa) CAS_ALL(casl) CAS_ALL(casal)
 CASP_ALL(casp) CASP_ALL(caspa) CASP_ALL(caspl) CASP_ALL(caspal)
 EXCLUSIVE(ldxr,stxr,uint64_t,x) EXCLUSIVE(ldxr,stxr,uint32_t,w)
 EXCLUSIVE(ldxrb,stxrb,uint8_t,w) EXCLUSIVE(ldxrh,stxrh,uint16_t,w)
 EXCLUSIVE(ldaxr,stlxr,uint64_t,x) EXCLUSIVE(ldaxr,stlxr,uint32_t,w)
 EXCLUSIVE(ldaxrb,stlxrb,uint8_t,w) EXCLUSIVE(ldaxrh,stlxrh,uint16_t,w)
 PAIR(ldxp,stxp,uint64_t,x) PAIR(ldxp,stxp,uint32_t,w)
 PAIR(ldaxp,stlxp,uint64_t,x) PAIR(ldaxp,stlxp,uint32_t,w)
 ARM_ROW(clrex,x,cleared,uint64_t cell=input,x;unsigned s;asm volatile("ldxr %0,[%2]\n clrex\n stxr %w1,xzr,[%2]":"=&r"(x),"=&r"(s):"r"(&cell):"memory");ARM_OK(s==1&&cell==x))
 LOAD_SET(ldar,,) STORE_SET(stlr,,)
 LOAD_SET(ldlar,LOR_GUARD,ATTR_LOR) STORE_SET(stllr,LOR_GUARD,ATTR_LOR)
 LOAD_SET(ldapr,RCPC_GUARD,ATTR_RCPC)
 LOAD_SET(ldapur,RCPC2_GUARD,ATTR_RCPC2) STORE_SET(stlur,RCPC2_GUARD,ATTR_RCPC2)
 ORDER_LOAD(ldapursb,int8_t,x,RCPC2_GUARD,ATTR_RCPC2,a)
 ORDER_LOAD(ldapursh,int16_t,x,RCPC2_GUARD,ATTR_RCPC2,a)
 ORDER_LOAD(ldapursw,int32_t,x,RCPC2_GUARD,ATTR_RCPC2,a)
 ARM_ROW(dmb,ish,roundtrip,volatile int x=1;asm volatile("dmb ish":::"memory");ARM_OK(x==1))
 ARM_ROW(dsb,ish,roundtrip,volatile int x=2;asm volatile("dsb ish":::"memory");ARM_OK(x==2))
 ARM_ROW(isb,sy,roundtrip,volatile int x=3;asm volatile("isb":::"memory");ARM_OK(x==3))
 CRC_CASE(crc32b,uint8_t,w,0xedb88320U) CRC_CASE(crc32h,uint16_t,w,0xedb88320U)
 CRC_CASE(crc32w,uint32_t,w,0xedb88320U) CRC_CASE(crc32x,uint64_t,x,0xedb88320U)
 CRC_CASE(crc32cb,uint8_t,w,0x82f63b78U) CRC_CASE(crc32ch,uint16_t,w,0x82f63b78U)
 CRC_CASE(crc32cw,uint32_t,w,0x82f63b78U) CRC_CASE(crc32cx,uint64_t,x,0x82f63b78U)
};
#elif defined(__x86_64__)
static bool feature(unsigned leaf, unsigned slot,unsigned bit){
 unsigned r[4]{};
 return __get_cpuid_count(leaf,0,r,r+1,r+2,r+3)&&(r[slot]&(1u<<bit));
}
#define X_ROW(id,cond,...) {"isa.x86_64." #id, []()->unsigned char{if(!(cond))return 13; __VA_ARGS__ }},
#define X_MEM(op,cond) X_ROW(op.m8.preserve,cond,asm volatile(#op " %0"::"m"(input):"memory");return input==0x83f1a72e891ea6d3ULL?0:10;)
#define X_HINT(op,cond) X_ROW(op.no_operands.preserve,cond,uint64_t x=input;asm volatile(#op:"+r"(x)::"memory");return x==input?0:10;)
#define X_RANDOM(op,reg,T,cap) X_ROW(op.T.carry,cap,for(int i=0;i<128;i++){T x;unsigned char carry;asm volatile(#op " %" #reg "0; setc %1":"=r"(x),"=qm"(carry)::"cc");if(carry)return 0;if(x!=0)return 10;}return 14;)
#define X_CRC(T,reg,suffix) X_ROW(crc32.T.pattern,feature(1,2,20),T x=T(input);uint64_t r=0;asm volatile("crc32" #suffix " %1,%" #reg "0":"+r"(r):"r"(x));return r==crc(x,0x82f63b78U)?0:10;)
#define X_CLOCK(op,cap) X_ROW(op.u64.monotonic,cap,uint64_t last=0;for(int i=0;i<4;i++){unsigned lo,hi;asm volatile("lfence; " #op "; lfence":"=a"(lo),"=d"(hi)::"ecx","memory");uint64_t now=(uint64_t(hi)<<32)|lo;if(now<last)return 10;last=now;}return 0;)
const Test tests[]={
 X_ROW(cpuid.leaf0.vendor,true,unsigned a,b,c,d;__cpuid(0,a,b,c,d);return a>0&&(b|c|d)?0:10;)
 X_ROW(rdpid.r64.stable,feature(7,2,22),for(int i=0;i<16;i++){uint64_t a,b;asm volatile("rdpid %0; rdpid %1":"=&r"(a),"=&r"(b));if(a==b&&a<=UINT32_MAX)return 0;}return 10;)
 X_ROW(movdiri.m64.pattern,feature(7,2,27),alignas(64) uint64_t cell=0;uint64_t x=input;asm volatile("movdiri %1,%0; mfence":"=m"(cell):"r"(x):"memory");return cell==x?0:10;)
 X_ROW(movdiri.m32.pattern,feature(7,2,27),alignas(64) uint32_t cell=0;uint32_t x=input;asm volatile("movdiri %1,%0; mfence":"=m"(cell):"r"(x):"memory");return cell==x?0:10;)
 X_CRC(uint8_t,k,b)
 X_CRC(uint16_t,k,w)
 X_CRC(uint32_t,k,l)
 X_CRC(uint64_t,q,q)
 X_CLOCK(rdtsc,feature(1,3,4))
 X_CLOCK(rdtscp,feature(0x80000001,3,27))
 X_RANDOM(rdrand,w,uint16_t,feature(1,2,30))
 X_RANDOM(rdrand,k,uint32_t,feature(1,2,30))
 X_RANDOM(rdrand,q,uint64_t,feature(1,2,30))
 X_RANDOM(rdseed,w,uint16_t,feature(7,1,18))
 X_RANDOM(rdseed,k,uint32_t,feature(7,1,18))
 X_RANDOM(rdseed,q,uint64_t,feature(7,1,18))
 X_HINT(lfence,true) X_HINT(mfence,true) X_HINT(sfence,true)
 X_HINT(nop,true) X_HINT(pause,true) X_HINT(serialize,feature(7,3,14))
 X_MEM(prefetchnta,true) X_MEM(prefetcht0,true) X_MEM(prefetcht1,true) X_MEM(prefetcht2,true)
 X_MEM(prefetchwt1,feature(7,2,0))
 X_MEM(prefetchw,feature(0x80000001,2,8))
};
#endif
size_t count(){return std::size(tests);}
const char* name(size_t i){return tests[i].id;}
unsigned char run(size_t i){return tests[i].run();}
}
EXPORT_SUITE(isa_system);
