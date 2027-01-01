#define CALC(T,n,scalar,exec,expr) \
 v.real<T>(edge);exec;v.w=v.a; \
 for(unsigned i=0;i<(scalar?1:n/sizeof(T));++i){ \
 [[maybe_unused]] T a=v.a.get<T>(i),b=v.b.get<T>(i),c=v.c.get<T>(i); \
 v.w.set<T>(i,expr);}return v.r.matches(v.w,n);
#define REAL_PAIR(op,feature,T,expr) \
 FP(op,xmm,feature,CALC(T,16,true,XS(op),expr)) \
 FP(v##op,xmm,avx,CALC(T,16,true,XV(v##op),expr))
#define MATH4(op,expr) \
 REAL_PAIR(op##ss,sse,float,expr) REAL_PAIR(op##sd,sse2,double,expr) \
 SIMD(op##ps,xmm,sse,CALC(float,16,false,XS(op##ps),expr)) \
 SIMD(op##pd,xmm,sse2,CALC(double,16,false,XS(op##pd),expr)) \
 SIMD(v##op##ps,ymm,avx,CALC(float,32,false,YV(v##op##ps),expr)) \
 SIMD(v##op##pd,ymm,avx,CALC(double,32,false,YV(v##op##pd),expr)) \
 SIMD(v##op##ps,zmm,avx512f,CALC(float,64,false,ZVV(v##op##ps),expr)) \
 SIMD(v##op##pd,zmm,avx512f,CALC(double,64,false,ZVV(v##op##pd),expr))
MATH4(add,a+b)
MATH4(sub,a-b)
MATH4(mul,a*b)
MATH4(div,a/b)
MATH4(max,std::max(a,b))
MATH4(min,std::min(a,b))
REAL_PAIR(movss,sse,float,b)
REAL_PAIR(movsd,sse2,double,b)
REAL_PAIR(sqrtss,sse,float,std::sqrt(b))
REAL_PAIR(sqrtsd,sse2,double,std::sqrt(b))
#define SQUARE(op,T) \
 SIMD(op,xmm,sse2,v.real<T>(edge);v.a=v.b;XU(op);LANES(16,T,std::sqrt(a))) \
 SIMD(v##op,ymm,avx,v.real<T>(edge);v.a=v.b;YU(v##op);LANES(32,T,std::sqrt(a))) \
 SIMD(v##op,zmm,avx512f,v.real<T>(edge);v.a=v.b;ZU(v##op);LANES(64,T,std::sqrt(a)))
SQUARE(sqrtps,float)
SQUARE(sqrtpd,double)
#define APPROX(n,invroot,scalar,exec) \
 v.real<float>(edge);v.a=v.b;v.a.set<float>(0,edge?9:4);v.b=v.a;exec; \
 for(unsigned i=0;i<(scalar?1:n/4);++i){double a=v.a.get<float>(i);double wanted=1./(invroot?std::sqrt(a):a); \
 if(!(std::abs(v.r.get<float>(i)-wanted)<=wanted*0.000367))return false;}return true;
#define RECIP(op,invroot) \
 SIMD(op##ps,xmm,sse,APPROX(16,invroot,false,XU(op##ps))) \
 SIMD(v##op##ps,ymm,avx,APPROX(32,invroot,false,YU(v##op##ps))) \
 FP(op##ss,xmm,sse,APPROX(16,invroot,true,XS(op##ss))) \
 FP(v##op##ss,xmm,avx,APPROX(16,invroot,true,XV(v##op##ss)))
RECIP(rcp,false)
RECIP(rsqrt,true)
#define LOGIC(op,T,expr) \
 SIMD(op,xmm,sse2,XS(op);LANES(16,T,expr)) \
 SIMD(v##op,ymm,avx,YV(v##op);LANES(32,T,expr))
LOGIC(andps,u32,a&b)
LOGIC(andpd,u64,a&b)
LOGIC(andnps,u32,~a&b)
LOGIC(andnpd,u64,~a&b)
LOGIC(orps,u32,a|b)
LOGIC(orpd,u64,a|b)
LOGIC(xorps,u32,a^b)
LOGIC(xorpd,u64,a^b)
#define FCMP(T,B,n,scalar,exec) \
 v.real<T>(edge);exec;v.w=v.a;for(unsigned i=0;i<(scalar?1:n/sizeof(T));++i) \
 v.w.set<B>(i,v.a.get<T>(i)<v.b.get<T>(i)?B(-1):B(0));return v.r.matches(v.w,n);
#define COMPARE(s,p,T,B) \
 FP(s,xmm,sse2,FCMP(T,B,16,true,X(#s " $1,%%xmm1,%%xmm0"))) \
 FP(v##s,xmm,avx,FCMP(T,B,16,true,X("v" #s " $1,%%xmm1,%%xmm0,%%xmm0"))) \
 SIMD(p,xmm,sse2,FCMP(T,B,16,false,X(#p " $1,%%xmm1,%%xmm0"))) \
 SIMD(v##p,ymm,avx,FCMP(T,B,32,false,Y("v" #p " $1,%%ymm1,%%ymm0,%%ymm0")))
COMPARE(cmpss,cmpps,float,u32)
COMPARE(cmpsd,cmppd,double,u64)
#define COMI(op,T,cap) \
 FP(op,xmm,cap,v.real<T>(edge);u8 below,equal,unordered; \
 asm volatile(LOAD("xmm","movdqu") #op " %%xmm1,%%xmm0\n\tsetb %0\n\tsetz %1\n\tsetp %2": \
 "=q"(below),"=q"(equal),"=q"(unordered):[a]"m"(v.a),[b]"m"(v.b),[c]"m"(v.c):"xmm0","xmm1","xmm2","cc"); \
 return below==edge&&!equal&&!unordered;)
COMI(comiss,float,sse)
COMI(comisd,double,sse2)
COMI(ucomiss,float,sse)
COMI(ucomisd,double,sse2)
COMI(vcomiss,float,avx)
COMI(vcomisd,double,avx)
COMI(vucomiss,float,avx)
COMI(vucomisd,double,avx)
#define ROUND_PAIR(s,p,T) \
 FP(s,xmm,sse41,v.b.set<T>(0,edge?-2.75:1.5);X(#s " $3,%%xmm1,%%xmm0");return v.r.get<T>(0)==(edge?-2:1);) \
 FP(v##s,xmm,avx,v.b.set<T>(0,edge?-2.75:1.5);X("v" #s " $3,%%xmm1,%%xmm0,%%xmm0");return v.r.get<T>(0)==(edge?-2:1);) \
 SIMD(p,xmm,sse41,v.real<T>(edge);v.a.set<T>(0,edge?-2.75:1.5);X(#p " $3,%%xmm0,%%xmm0");LANES(16,T,std::trunc(a))) \
 SIMD(v##p,ymm,avx,v.real<T>(edge);v.a.set<T>(0,edge?-2.75:1.5);Y("v" #p " $3,%%ymm0,%%ymm0");LANES(32,T,std::trunc(a)))
ROUND_PAIR(roundss,roundps,float)
ROUND_PAIR(roundsd,roundpd,double)
#define FMA_GROUP(name,expr) \
 FP(name##ss,xmm,fma,CALC(float,16,true,X(#name "ss %%xmm2,%%xmm1,%%xmm0"),expr)) \
 FP(name##sd,xmm,fma,CALC(double,16,true,X(#name "sd %%xmm2,%%xmm1,%%xmm0"),expr)) \
 FMA_PACK(name,expr)
#define FMA_PACK(name,expr) \
 SIMD(name##ps,ymm,fma,CALC(float,32,false,Y(#name "ps %%ymm2,%%ymm1,%%ymm0"),expr)) \
 SIMD(name##pd,ymm,fma,CALC(double,32,false,Y(#name "pd %%ymm2,%%ymm1,%%ymm0"),expr))
#define FMA_ORDER(n,m,z) \
 FMA_GROUP(vfmadd##n,m+z) FMA_GROUP(vfmsub##n,m-z) \
 FMA_GROUP(vfnmadd##n,-(m)+z) FMA_GROUP(vfnmsub##n,-(m)-z) \
 FMA_PACK(vfmaddsub##n,m+(i%2?z:-z)) FMA_PACK(vfmsubadd##n,m+(i%2?-z:z))
FMA_ORDER(132,a*c,b)
FMA_ORDER(213,b*a,c)
FMA_ORDER(231,b*c,a)
#define MXCSR(op,load,store,cap) FP(op,m32,cap,u32 wanted=edge?0x5f80:0x3f80,actual; \
 asm volatile(load " %1\n\t" store " %0":"=m"(actual):"m"(wanted):"memory");return actual==wanted;)
MXCSR(ldmxcsr,"ldmxcsr","stmxcsr",sse)
MXCSR(stmxcsr,"ldmxcsr","stmxcsr",sse)
MXCSR(vldmxcsr,"vldmxcsr","stmxcsr",avx)
MXCSR(vstmxcsr,"ldmxcsr","vstmxcsr",avx)
#define FLOAT_INT(op,T,cap,truncate) \
 FP(op,r64,cap,T x=edge?-3.75:1.25;i64 y;asm volatile(#op " %1,%0":"=r"(y):"m"(x));return y==(edge?(truncate?-3:-4):1);) \
 FP(op,r32,cap,T x=edge?-3.75:1.25;i32 y;asm volatile(#op " %1,%0":"=r"(y):"m"(x));return y==(edge?(truncate?-3:-4):1);)
#define TO_INT(op,T,truncate) FLOAT_INT(op,T,sse2,truncate) FLOAT_INT(v##op,T,avx,truncate)
TO_INT(cvtss2si,float,false)
TO_INT(cvtsd2si,double,false)
TO_INT(cvttss2si,float,true)
TO_INT(cvttsd2si,double,true)
#define FROM_INT(op,T) \
 FP(op,r64,sse2,i64 x=edge?-123:256;T y;asm volatile(#op " %1,%0":"=x"(y):"r"(x));return y==T(x);) \
 FP(v##op,r64,avx,i64 x=edge?-123:256;T y;asm volatile("v" #op " %1,%%xmm0,%0":"=x"(y):"r"(x):"xmm0");return y==T(x);)
FROM_INT(cvtsi2ss,float)
FROM_INT(cvtsi2sd,double)
#define PREC(op,T,D) \
 FP(op,xmm,sse2,v.real<T>(edge);XS(op);return v.r.get<D>(0)==D(v.b.get<T>(0));) \
 FP(v##op,xmm,avx,v.real<T>(edge);XV(v##op);return v.r.get<D>(0)==D(v.b.get<T>(0));)
PREC(cvtss2sd,float,double)
PREC(cvtsd2ss,double,float)
#define CONVERT(op,T,D) \
 SIMD(op,xmm,sse2,v.real<T>(edge);XU(op);for(unsigned i=0;i<16/std::max(sizeof(T),sizeof(D));++i) \
 if(v.r.get<D>(i)!=D(v.a.get<T>(i)))return false;return true;) \
 SIMD(v##op,xmm,avx,v.real<T>(edge);XU(v##op);for(unsigned i=0;i<16/std::max(sizeof(T),sizeof(D));++i) \
 if(v.r.get<D>(i)!=D(v.a.get<T>(i)))return false;return true;)
CONVERT(cvtdq2pd,i32,double)
CONVERT(cvtdq2ps,i32,float)
CONVERT(cvtpd2dq,double,i32)
CONVERT(cvtpd2ps,double,float)
CONVERT(cvtps2dq,float,i32)
CONVERT(cvtps2pd,float,double)
CONVERT(cvttpd2dq,double,i32)
CONVERT(cvttps2dq,float,i32)
SIMD(vcvtph2ps,xmm,f16c,v.a.set<u16>(0,edge?0xc000:0x3c00);XU(vcvtph2ps);return v.r.get<float>(0)==(edge?-2:1);)
SIMD(vcvtps2ph,xmm,f16c,v.a.set<float>(0,edge?-2:1);X("vcvtps2ph $0,%%xmm0,%%xmm0");return v.r.get<u16>(0)==(edge?0xc000:0x3c00);)

// Capture status immediately after the operation. Env restores the worker's
// MXCSR even if a case fails. The operands are exact and traps remain masked.
#define EXCEPTION(op,condition,T,left,right,wanted,status) \
 {{"fp.x86_64." #op ".xmm." #condition "_positive","fp.x86_64." #op ".xmm." #condition "_negative"},Cap::sse2,+[](unsigned edge)->bool{ \
 T a=edge?-T(left):T(left),b=T(right),value;u32 flags; \
 asm volatile(#op " %2,%0\n\tstmxcsr %1":"+x"(a),"=m"(flags):"x"(b):"memory"); \
 value=a;T reference=edge?-T(wanted):T(wanted); \
 if((flags&63)!=(status)){std::fprintf(stderr,"MXCSR flags=0x%x expected=0x%x",flags&63,unsigned(status));return false;} \
 return std::memcmp(&value,&reference,sizeof(T))==0;}},
#define EDGE_GROUP(s,T) \
 EXCEPTION(div##s,divide_by_zero,T,1,0,std::numeric_limits<T>::infinity(),4) \
 EXCEPTION(mul##s,signed_zero,T,0,2,0,0) \
 EXCEPTION(mul##s,overflow,T,std::numeric_limits<T>::max(),2,std::numeric_limits<T>::infinity(),40) \
 EXCEPTION(mul##s,denormal,T,std::numeric_limits<T>::denorm_min(),2,2*std::numeric_limits<T>::denorm_min(),2) \
 {{"fp.x86_64.div" #s ".xmm.zero_over_zero","fp.x86_64.div" #s ".xmm.infinity_over_infinity"},Cap::sse2,+[](unsigned edge)->bool{ \
 T a=edge?std::numeric_limits<T>::infinity():T(0);u32 flags; \
 asm volatile("div" #s " %0,%0\n\tstmxcsr %1":"+x"(a),"=m"(flags)::"memory");return std::isnan(a)&&(flags&63)==1;}},
EDGE_GROUP(ss,float)
EDGE_GROUP(sd,double)
#undef EDGE_GROUP
#undef EXCEPTION
