#define BOTH(op,cap,...) \
 SIMD(op,xmm,cap,XS(op);__VA_ARGS__) \
 SIMD(v##op,xmm,avx,XV(v##op);__VA_ARGS__)
#define UNARY(op,cap,...) \
 SIMD(op,xmm,cap,XU(op);__VA_ARGS__) \
 SIMD(v##op,xmm,avx,XU(v##op);__VA_ARGS__)
#define IMM(op,cap,value,...) \
 SIMD(op,xmm,cap,X(#op " $" #value ",%%xmm1,%%xmm0");__VA_ARGS__) \
 SIMD(v##op,xmm,avx,X("v" #op " $" #value ",%%xmm1,%%xmm0,%%xmm0");__VA_ARGS__)
#define IMM1(op,cap,value,...) \
 SIMD(op,xmm,cap,X(#op " $" #value ",%%xmm0,%%xmm0");__VA_ARGS__) \
 SIMD(v##op,xmm,avx,X("v" #op " $" #value ",%%xmm0,%%xmm0");__VA_ARGS__)
#define EXPAND(op,T,D) UNARY(op,sse41,LANES(16,D,v.a.get<T>(i)))
EXPAND(pmovsxbd,i8,i32)
EXPAND(pmovsxbq,i8,i64)
EXPAND(pmovsxbw,i8,i16)
EXPAND(pmovsxdq,i32,i64)
EXPAND(pmovsxwd,i16,i32)
EXPAND(pmovsxwq,i16,i64)
EXPAND(pmovzxbd,u8,u32)
EXPAND(pmovzxbq,u8,u64)
EXPAND(pmovzxbw,u8,u16)
EXPAND(pmovzxdq,u32,u64)
EXPAND(pmovzxwd,u16,u32)
EXPAND(pmovzxwq,u16,u64)
#define PACK(op,cap,T,D) BOTH(op,cap,LANES(16,D,saturate<D>((i<16/sizeof(T)?v.a:v.b).get<T>(i%(16/sizeof(T))))))
PACK(packssdw,sse2,i32,i16)
PACK(packsswb,sse2,i16,i8)
PACK(packuswb,sse2,i16,u8)
PACK(packusdw,sse41,i32,u16)
#define UNPACK(op,T,offset) BOTH(op,sse2,LANES(16,T,(i%2?v.b:v.a).get<T>(i/2+offset)))
UNPACK(punpckhbw,u8,8)
UNPACK(punpckhwd,u16,4)
UNPACK(punpckhdq,u32,2)
UNPACK(punpckhqdq,u64,1)
UNPACK(punpcklbw,u8,0)
UNPACK(punpcklwd,u16,0)
UNPACK(punpckldq,u32,0)
UNPACK(punpcklqdq,u64,0)
UNPACK(unpckhps,u32,2)
UNPACK(unpckhpd,u64,1)
UNPACK(unpcklps,u32,0)
UNPACK(unpcklpd,u64,0)
BOTH(pmuldq,sse41,LANES(16,i64,i64(v.a.get<i32>(2*i))*v.b.get<i32>(2*i)))
BOTH(pmuludq,sse2,LANES(16,u64,u64(v.a.get<u32>(2*i))*v.b.get<u32>(2*i)))
BOTH(pmaddwd,sse2,LANES(16,i32,i64(v.a.get<i16>(2*i))*v.b.get<i16>(2*i)+v.a.get<i16>(2*i+1)*v.b.get<i16>(2*i+1)))
BOTH(pmaddubsw,ssse3,LANES(16,i16,saturate<i16>(v.a.get<u8>(2*i)*v.b.get<i8>(2*i)+v.a.get<u8>(2*i+1)*v.b.get<i8>(2*i+1))))
BOTH(psadbw,sse2,for(unsigned i=0;i<2;++i){u64 sum=0;for(unsigned j=8*i;j<8*i+8;++j)sum+=std::abs(v.a.data[j]-v.b.data[j]);v.w.set<u64>(i,sum);}return v.r.matches(v.w,16);)
IMM(mpsadbw,sse41,0,for(unsigned i=0;i<8;++i){int sum=0;for(unsigned j=0;j<4;++j)sum+=std::abs(v.a.data[i+j]-v.b.data[j]);v.w.set<u16>(i,sum);}return v.r.matches(v.w,16);)
UNARY(phminposuw,sse41,unsigned n=0;for(unsigned i=1;i<8;++i)if(v.a.get<u16>(i)<v.a.get<u16>(n))n=i;v.w.set<u16>(0,v.a.get<u16>(n));v.w.set<u16>(1,n);return v.r.matches(v.w,16);)
#define HORIZ(op,T,sg,sat) BOTH(op,ssse3,for(unsigned i=0;i<16/sizeof(T);++i){ \
 auto& src=i<8/sizeof(T)?v.a:v.b;unsigned j=(i*2)%(16/sizeof(T)); \
 i64 val=i64(src.get<T>(j)) sg i64(src.get<T>(j+1));v.w.set<T>(i,sat?saturate<T>(val):T(val));}return v.r.matches(v.w,16);)
HORIZ(phaddw,i16,+,false)
HORIZ(phaddd,i32,+,false)
HORIZ(phaddsw,i16,+,true)
HORIZ(phsubw,i16,-,false)
HORIZ(phsubd,i32,-,false)
HORIZ(phsubsw,i16,-,true)
#define FP_HORIZ(op,T,sg) \
 SIMD(op,xmm,sse3,v.real<T>(edge);XS(op);LANES(16,T,(i<8/sizeof(T)?v.a:v.b).get<T>((i*2)%(16/sizeof(T))) sg (i<8/sizeof(T)?v.a:v.b).get<T>((i*2+1)%(16/sizeof(T))))) \
 SIMD(v##op,xmm,avx,v.real<T>(edge);XV(v##op);LANES(16,T,(i<8/sizeof(T)?v.a:v.b).get<T>((i*2)%(16/sizeof(T))) sg (i<8/sizeof(T)?v.a:v.b).get<T>((i*2+1)%(16/sizeof(T)))))
FP_HORIZ(haddps,float,+)
FP_HORIZ(hsubps,float,-)
FP_HORIZ(haddpd,double,+)
FP_HORIZ(hsubpd,double,-)
#define ADDSUB(op,T) \
 SIMD(op,xmm,sse3,CALC(T,16,false,XS(op),i%2?a+b:a-b)) \
 SIMD(v##op,ymm,avx,CALC(T,32,false,YV(v##op),i%2?a+b:a-b))
ADDSUB(addsubps,float)
ADDSUB(addsubpd,double)
#define DOT(op,T) \
 SIMD(op,xmm,sse41,v.real<T>(edge);X(#op " $255,%%xmm1,%%xmm0");T sum=0;for(unsigned j=0;j<16/sizeof(T);j++)sum+=v.a.get<T>(j)*v.b.get<T>(j);LANES(16,T,sum)) \
 SIMD(v##op,xmm,avx,v.real<T>(edge);X("v" #op " $255,%%xmm1,%%xmm0,%%xmm0");T sum=0;for(unsigned j=0;j<16/sizeof(T);j++)sum+=v.a.get<T>(j)*v.b.get<T>(j);LANES(16,T,sum))
DOT(dpps,float)
DOT(dppd,double)
IMM(palignr,ssse3,5,LANES(16,u8,i<11?v.b.data[i+5]:v.a.data[i-11]))
BOTH(pshufb,ssse3,LANES(16,u8,(b&128)?0:v.a.data[b&15]))
IMM1(pshufd,sse2,27,LANES(16,u32,v.a.get<u32>(3-i)))
IMM1(pshuflw,sse2,27,LANES(16,u16,i<4?v.a.get<u16>(3-i):a))
IMM1(pshufhw,sse2,27,LANES(16,u16,i>=4?v.a.get<u16>(11-i):a))
IMM(shufps,sse,27,LANES(16,u32,(i<2?v.a:v.b).get<u32>(3-i)))
IMM(shufpd,sse2,1,LANES(16,u64,(i==0?v.a:v.b).get<u64>(1-i)))
IMM(blendps,sse41,10,LANES(16,u32,i%2?b:a))
IMM(blendpd,sse41,2,LANES(16,u64,i%2?b:a))
IMM(pblendw,sse41,170,LANES(16,u16,i%2?b:a))
#define VARBLEND(op,T) \
 SIMD(op,xmm,sse41,X(#op " %%xmm0,%%xmm1,%%xmm0");LANES(16,T,a>>(8*sizeof(T)-1)?b:a)) \
 SIMD(v##op,xmm,avx,X("v" #op " %%xmm2,%%xmm1,%%xmm0,%%xmm0");LANES(16,T,c>>(8*sizeof(T)-1)?b:a))
VARBLEND(blendvps,u32)
VARBLEND(blendvpd,u64)
VARBLEND(pblendvb,u8)
#define SHIFT_OP(op,T,what) \
 SIMD(op,xmm,sse2,X(#op " $3,%%xmm0");LANES(16,T,what)) \
 SIMD(v##op,xmm,avx,X("v" #op " $3,%%xmm0,%%xmm0");LANES(16,T,what))
SHIFT_OP(psllw,u16,a<<3)
SHIFT_OP(pslld,u32,a<<3)
SHIFT_OP(psllq,u64,a<<3)
SHIFT_OP(psrlw,u16,a>>3)
SHIFT_OP(psrld,u32,a>>3)
SHIFT_OP(psrlq,u64,a>>3)
SHIFT_OP(psraw,i16,a>>3)
SHIFT_OP(psrad,i32,a>>3)
SHIFT_OP(pslldq,u8,i>=3?v.a.data[i-3]:0)
SHIFT_OP(psrldq,u8,i<13?v.a.data[i+3]:0)
#define INSERT_EXTRACT(ins,ext,T,cap) \
 SIMD(ins,xmm,cap,X(#ins " $1,%[b],%%xmm0");LANES(16,T,i==1?v.b.get<T>(0):a)) \
 SIMD(v##ins,xmm,avx,X("v" #ins " $1,%[b],%%xmm0,%%xmm0");LANES(16,T,i==1?v.b.get<T>(0):a)) \
 SIMD(ext,xmm,cap,asm volatile("movdqu %1,%%xmm0\n\t" #ext " $1,%%xmm0,%0":"=m"(v.r):"m"(v.a):"xmm0");return v.r.get<T>(0)==v.a.get<T>(1);) \
 SIMD(v##ext,xmm,avx,asm volatile("movdqu %1,%%xmm0\n\tv" #ext " $1,%%xmm0,%0":"=m"(v.r):"m"(v.a):"xmm0");return v.r.get<T>(0)==v.a.get<T>(1);)
INSERT_EXTRACT(pinsrb,pextrb,u8,sse41)
INSERT_EXTRACT(pinsrd,pextrd,u32,sse41)
INSERT_EXTRACT(pinsrq,pextrq,u64,sse41)
INSERT_EXTRACT(pinsrw,pextrw,u16,sse41)
IMM(insertps,sse41,16,LANES(16,u32,i==1?v.b.get<u32>(0):a))
SIMD(extractps,xmm,sse41,asm volatile("movdqu %1,%%xmm0\n\textractps $1,%%xmm0,%0":"=m"(v.r):"m"(v.a):"xmm0");return v.r.get<u32>(0)==v.a.get<u32>(1);)
SIMD(vextractps,xmm,avx,asm volatile("movdqu %1,%%xmm0\n\tvextractps $1,%%xmm0,%0":"=m"(v.r):"m"(v.a):"xmm0");return v.r.get<u32>(0)==v.a.get<u32>(1);)
#define VTEST(op,cap) SIMD(op,xmm,cap,u8 zero;if(edge)v.a=Vec{};asm volatile("movdqu %1,%%xmm0\n\t" #op " %%xmm0,%%xmm0\n\tsetz %0":"=q"(zero):"m"(v.a):"xmm0","cc");return zero==edge;)
VTEST(ptest,sse41)
VTEST(vptest,avx)
VTEST(vtestps,avx)
VTEST(vtestpd,avx)
SIMD(pextrw,r32,sse2,u32 out;asm volatile("movdqu %1,%%xmm0\n\tpextrw $3,%%xmm0,%0":"=r"(out):"m"(v.a):"xmm0");return out==v.a.get<u16>(3);)
SIMD(pinsrw,r32,sse2,u32 source=edge?0xffff:0x1324;asm volatile("movdqu %1,%%xmm0\n\tpinsrw $3,%2,%%xmm0\n\tmovdqu %%xmm0,%0":"=m"(v.r):"m"(v.a),"r"(source):"xmm0");v.w=v.a;v.w.set<u16>(3,u16(source));return v.r.matches(v.w,16);)
