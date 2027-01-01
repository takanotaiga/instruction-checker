#define WCV(op,cap,src,dst,from,to) SIMD(op,zmm,cap, \
 for(unsigned i=0;i<64/sizeof(src);++i)v.a.set<src>(i,src(edge?255-i:i+3)); \
 ZV(#op " %%" #from "0,%%" #to "0"); \
 for(unsigned i=0;i<64/std::max(sizeof(src),sizeof(dst));++i)if(v.r.get<dst>(i)!=dst(edge?255-i:i+3))return false;return true;)
#define QCONV(flt,type,reg) \
 WCV(vcvt##flt##2qq,avx512dq,type,i64,reg,zmm) WCV(vcvt##flt##2uqq,avx512dq,type,u64,reg,zmm) \
 WCV(vcvtt##flt##2qq,avx512dq,type,i64,reg,zmm) WCV(vcvtt##flt##2uqq,avx512dq,type,u64,reg,zmm) \
 WCV(vcvtqq2##flt,avx512dq,i64,type,zmm,reg) WCV(vcvtuqq2##flt,avx512dq,u64,type,zmm,reg)
QCONV(ps,float,ymm)
QCONV(pd,double,zmm)
WCV(vcvtpd2udq,avx512f,double,u32,zmm,ymm)
WCV(vcvttpd2udq,avx512f,double,u32,zmm,ymm)
WCV(vcvtps2udq,avx512f,float,u32,zmm,zmm)
WCV(vcvttps2udq,avx512f,float,u32,zmm,zmm)
WCV(vcvtudq2ps,avx512f,u32,float,zmm,zmm)
WCV(vcvtudq2pd,avx512f,u32,double,ymm,zmm)
#define UCONV(s,T) \
 FP(vcvt##s##2usi,r64,avx512f,T x=edge?3.75:1.25;u64 y;asm volatile("vcvt" #s "2usi %1,%0":"=r"(y):"m"(x));return y==(edge?4:1);) \
 FP(vcvtt##s##2usi,r64,avx512f,T x=edge?3.75:1.25;u64 y;asm volatile("vcvtt" #s "2usi %1,%0":"=r"(y):"m"(x));return y==(edge?3:1);) \
 FP(vcvtusi2##s,r64,avx512f,u64 x=edge?0x8000000000000000ull:123;T y;asm volatile("vcvtusi2" #s " %1,%%xmm0,%0":"=x"(y):"r"(x):"xmm0");return y==T(x);)
UCONV(ss,float)
UCONV(sd,double)
#define WINPUT(T) T x=edge?16:4;for(unsigned i=0;i<64/sizeof(T);++i){v.a.set<T>(i,x);v.b.set<T>(i,T(2));v.c.set<T>(i,T(0));}
#define WFP(op,s,p,T,cap,imm,expected) \
 FP(op##s,xmm,cap,WINPUT(T) X(#op #s " " imm "%%xmm0,%%xmm0,%%xmm0");return v.r.get<T>(0)==T(expected);) \
 SIMD(op##p,zmm,cap,WINPUT(T) ZV(#op #p " " imm "%%zmm0,%%zmm0");LANES(64,T,expected))
#define WFB(op,s,p,T,cap,imm,expected) \
 FP(op##s,xmm,cap,WINPUT(T) X(#op #s " " imm "%%xmm1,%%xmm0,%%xmm0");return v.r.get<T>(0)==T(expected);) \
 SIMD(op##p,zmm,cap,WINPUT(T) ZV(#op #p " " imm "%%zmm1,%%zmm0,%%zmm0");LANES(64,T,expected))
#define SPECIAL_SET(s,p,T) \
 WFP(vgetexp,s,p,T,avx512f,"",edge?4:2) \
 WFP(vgetmant,s,p,T,avx512f,"$0,",1) \
 WFP(vrcp14,s,p,T,avx512f,"",1/x) \
 WFP(vrsqrt14,s,p,T,avx512f,"",edge?0.25:0.5) \
 WFP(vrndscale,s,p,T,avx512f,"$0,",x) \
 FP(vreduce##s,xmm,avx512dq,v.a.set<T>(0,edge?-3.75:4.25);X("vreduce" #s " $1,%%xmm0,%%xmm0,%%xmm0");return v.r.get<T>(0)==T(0.25);) \
 SIMD(vreduce##p,zmm,avx512dq,for(unsigned j=0;j<64/sizeof(T);++j)v.a.set<T>(j,edge?-3.75:4.25);ZV("vreduce" #p " $1,%%zmm0,%%zmm0");LANES(64,T,0.25)) \
 WFB(vrange,s,p,T,avx512dq,"$0,",2) \
 WFB(vscalef,s,p,T,avx512f,"",x*4) \
 FP(vfixupimm##s,xmm,avx512f,WINPUT(T) X("vfixupimm" #s " $0,%%xmm2,%%xmm1,%%xmm0");return v.r.get<T>(0)==x;) \
 SIMD(vfixupimm##p,zmm,avx512f,WINPUT(T) ZV("vfixupimm" #p " $0,%%zmm2,%%zmm1,%%zmm0");LANES(64,T,x)) \
 FP(vfpclass##s,xmm,avx512dq,WINPUT(T) v.a.set<T>(0,edge?0:1);u32 m;asm volatile("vmovdqu %1,%%xmm0\n\tvfpclass" #s " $2,%%xmm0,%%k1\n\tkmovw %%k1,%0":"=r"(m):"m"(v.a):"xmm0");return m==edge;) \
 SIMD(vfpclass##p,zmm,avx512dq,WINPUT(T) v.a.set<T>(0,edge?0:1);u32 m;asm volatile("vmovdqu64 %1,%%zmm0\n\tvfpclass" #p " $2,%%zmm0,%%k1\n\tkmovw %%k1,%0":"=r"(m):"m"(v.a):"xmm0");return m==edge;)
SPECIAL_SET(ss,ps,float)
SPECIAL_SET(sd,pd,double)
// Exact cancellation uses the immediate's rounding direction for the
// subtraction too. Compare every bit so +0 and -0 are not interchangeable.
#define REDUCE_EXACT(s,p,T,mode,imm,zero) \
 FP(vreduce##s,xmm_##mode,avx512dq,WINPUT(T) \
    X("vreduce" #s " $" #imm ",%%xmm0,%%xmm0,%%xmm0"); \
    v.w.set<T>(0,T(zero));return v.r.matches(v.w,sizeof(T));) \
 SIMD(vreduce##p,zmm_##mode,avx512dq,WINPUT(T) \
    ZV("vreduce" #p " $" #imm ",%%zmm0,%%zmm0");LANES(64,T,zero))
REDUCE_EXACT(ss,ps,float,down,1,-0.0)
REDUCE_EXACT(sd,pd,double,down,1,-0.0)
REDUCE_EXACT(ss,ps,float,nearest,0,0.0)
REDUCE_EXACT(sd,pd,double,nearest,0,0.0)
#undef REDUCE_EXACT
