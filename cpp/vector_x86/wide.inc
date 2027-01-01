#define BROADCAST(op,cap,rep) SIMD(op,ymm,cap,Y(#op " %[a],%%ymm0");LANES(32,u8,v.a.data[i%rep]))
BROADCAST(vbroadcastsd,avx,8)
BROADCAST(vbroadcastss,avx,4)
BROADCAST(vbroadcastf128,avx,16)
BROADCAST(vbroadcasti128,avx2,16)
BROADCAST(vpbroadcastb,avx2,1)
BROADCAST(vpbroadcastw,avx2,2)
BROADCAST(vpbroadcastd,avx2,4)
BROADCAST(vpbroadcastq,avx2,8)
#define BC512(op,cap,rep) SIMD(op,zmm,cap,ZV(#op " %[a],%%zmm0");LANES(64,u8,v.a.data[i%rep]))
#define BROADCASTS(p) \
 BC512(p##32x2,avx512dq,8) BC512(p##32x4,avx512f,16) BC512(p##32x8,avx512dq,32) \
 BC512(p##64x2,avx512dq,16) BC512(p##64x4,avx512f,32)
BROADCASTS(vbroadcasti)
BROADCASTS(vbroadcastf)
#define MOV_MASK(op,cap,T) SIMD(op,ymm,cap,Y(#op " %[b],%%ymm0,%%ymm0");LANES(32,T,(a>>(sizeof(T)*8-1))?b:0))
MOV_MASK(vmaskmovps,avx,u32)
MOV_MASK(vmaskmovpd,avx,u64)
MOV_MASK(vpmaskmovd,avx2,u32)
MOV_MASK(vpmaskmovq,avx2,u64)
SIMD(vpblendd,ymm,avx2,Y("vpblendd $170,%%ymm1,%%ymm0,%%ymm0");LANES(32,u32,i%2?b:a))
#define VP128(kind,cap) \
 SIMD(vextract##kind##128,ymm,cap,Y("vextract" #kind "128 $1,%%ymm0,%%xmm0");LANES(16,u8,v.a.data[16+i])) \
 SIMD(vinsert##kind##128,ymm,cap,Y("vinsert" #kind "128 $1,%%xmm1,%%ymm0,%%ymm0");LANES(32,u8,i<16?a:v.b.data[i-16])) \
 SIMD(vperm2##kind##128,ymm,cap,Y("vperm2" #kind "128 $33,%%ymm1,%%ymm0,%%ymm0");LANES(32,u8,i<16?v.a.data[i+16]:v.b.data[i-16]))
VP128(i,avx2)
VP128(f,avx)
#define PART(suf,cap,reg,bytes) \
 SIMD(vextract##suf,zmm,cap,ZV("vextract" #suf " $1,%%zmm0,%%" #reg "0");LANES(bytes,u8,v.a.data[bytes+i])) \
 SIMD(vinsert##suf,zmm,cap,ZV("vinsert" #suf " $1,%%" #reg "1,%%zmm0,%%zmm0");LANES(64,u8,i>=bytes&&i<2*bytes?v.b.data[i-bytes]:a))
#define PARTS(k) PART(k##32x4,avx512f,xmm,16) PART(k##32x8,avx512dq,ymm,32) PART(k##64x2,avx512dq,xmm,16) PART(k##64x4,avx512f,ymm,32)
PARTS(i)
PARTS(f)
#define SHUFFLE512(op) SIMD(op,zmm,avx512f,ZV(#op " $228,%%zmm1,%%zmm0,%%zmm0");LANES(64,u8,i<32?a:b))
SHUFFLE512(vshuff32x4)
SHUFFLE512(vshuff64x2)
SHUFFLE512(vshufi32x4)
SHUFFLE512(vshufi64x2)
#define PERM32(op) SIMD(op,ymm,avx2,YV(op);LANES(32,u32,v.b.get<u32>(a&7)))
PERM32(vpermps)
PERM32(vpermd)
#define PERM64(op) SIMD(op,ymm,avx2,Y(#op " $27,%%ymm0,%%ymm0");LANES(32,u64,v.a.get<u64>(3-i)))
PERM64(vpermq)
PERM64(vpermpd)
SIMD(vpermilps,ymm,avx,Y("vpermilps $27,%%ymm0,%%ymm0");LANES(32,u32,v.a.get<u32>(i^3)))
SIMD(vpermilpd,ymm,avx,Y("vpermilpd $5,%%ymm0,%%ymm0");LANES(32,u64,v.a.get<u64>(i^1)))
SIMD(vpermw,zmm,avx512bw,ZVV(vpermw);LANES(64,u16,v.b.get<u16>(a&31)))
#define TABLES(suf,T,cap,n) \
 SIMD(vpermi2##suf,zmm,cap,ZV("vpermi2" #suf " %%zmm2,%%zmm1,%%zmm0");LANES(64,T,(a&n?v.c:v.b).get<T>(a&(n-1)))) \
 SIMD(vpermt2##suf,zmm,cap,ZV("vpermt2" #suf " %%zmm2,%%zmm1,%%zmm0");LANES(64,T,(b&n?v.c:v.a).get<T>(b&(n-1))))
TABLES(w,u16,avx512bw,32)
TABLES(d,u32,avx512f,16)
TABLES(q,u64,avx512f,8)
TABLES(ps,u32,avx512f,16)
TABLES(pd,u64,avx512f,8)
#define VARIABLE(op,T,expr) SIMD(op,ymm,avx2,YV(op);LANES(32,T,expr))
VARIABLE(vpsllvd,u32,b>=32?0:a<<b)
VARIABLE(vpsllvq,u64,b>=64?0:a<<b)
VARIABLE(vpsrlvd,u32,b>=32?0:a>>b)
VARIABLE(vpsrlvq,u64,b>=64?0:a>>b)
VARIABLE(vpsravd,i32,a>>std::min<u32>(u32(b),31))
SIMD(vpsllvw,zmm,avx512bw,ZVV(vpsllvw);LANES(64,u16,b>=16?0:u32(a)<<b))
SIMD(vpsrlvw,zmm,avx512bw,ZVV(vpsrlvw);LANES(64,u16,b>=16?0:a>>b))
SIMD(vpsravw,zmm,avx512bw,ZVV(vpsravw);LANES(64,i16,a>>std::min<u16>(u16(b),15)))
WIDE(vpsravq,i64,a>>std::min<u64>(u64(b),63))
SIMD(vpsraq,zmm,avx512f,ZV("vpsraq $7,%%zmm0,%%zmm0");LANES(64,i64,a>>7))
SIMD(vpabsq,zmm,avx512f,ZU(vpabsq);LANES(64,u64,a>>63?0-a:a))
#define MORE512(suf,T,n) \
 SIMD(vprol##suf,zmm,avx512f,ZV("vprol" #suf " $3,%%zmm0,%%zmm0");LANES(64,T,std::rotl(a,3))) \
 SIMD(vpror##suf,zmm,avx512f,ZV("vpror" #suf " $3,%%zmm0,%%zmm0");LANES(64,T,std::rotr(a,3))) \
 WIDE(vprolv##suf,T,std::rotl(a,int(b&63))) WIDE(vprorv##suf,T,std::rotr(a,int(b&63))) \
 SIMD(valign##suf,zmm,avx512f,ZV("valign" #suf " $1,%%zmm1,%%zmm0,%%zmm0");LANES(64,T,i+1<n?v.b.get<T>(i+1):v.a.get<T>(0))) \
 SIMD(vpternlog##suf,zmm,avx512f,ZV("vpternlog" #suf " $150,%%zmm2,%%zmm1,%%zmm0");LANES(64,T,a^b^c)) \
 SIMD(vplzcnt##suf,zmm,avx512cd,ZU(vplzcnt##suf);LANES(64,T,std::countl_zero(a))) \
 SIMD(vpconflict##suf,zmm,avx512cd,ZU(vpconflict##suf);for(unsigned i=0;i<n;++i){T z=0;for(unsigned j=0;j<i;++j)if(v.a.get<T>(i)==v.a.get<T>(j))z|=T(1)<<j;v.w.set<T>(i,z);}return v.r.matches(v.w,64);)
MORE512(d,u32,16)
MORE512(q,u64,8)
#define MASK_RESULT(instr,copy,T,expr) \
 u64 bits=0,wanted=0; \
 asm volatile(LOAD("zmm","vmovdqu64") instr " %%zmm1,%%zmm0,%%k1\n\t" copy " %%k1,%[bits]" \
 : [bits]"+m"(bits):[a]"m"(v.a),[b]"m"(v.b),[c]"m"(v.c):"xmm0","xmm1","xmm2","memory"); \
 for(unsigned i=0;i<64/sizeof(T);++i){T a=v.a.get<T>(i),b=v.b.get<T>(i);if(expr)wanted|=u64(1)<<i;}return bits==wanted;
#define MASK_GROUP(s,T,U,cap,copy) \
 SIMD(vpcmp##s,zmm,cap,MASK_RESULT("vpcmp" #s " $1,",copy,T,a<b)) \
 SIMD(vpcmpu##s,zmm,cap,MASK_RESULT("vpcmpu" #s " $1,",copy,U,a<b)) \
 SIMD(vptestm##s,zmm,cap,MASK_RESULT("vptestm" #s,copy,U,(a&b)!=0)) \
 SIMD(vptestnm##s,zmm,cap,MASK_RESULT("vptestnm" #s,copy,U,(a&b)==0))
MASK_GROUP(b,i8,u8,avx512bw,"kmovq")
MASK_GROUP(w,i16,u16,avx512bw,"kmovd")
MASK_GROUP(d,i32,u32,avx512f,"kmovw")
MASK_GROUP(q,i64,u64,avx512f,"kmovw")
#define K5 "movl $5,%%eax\n\tkmovw %%eax,%%k1\n\t"
#define KEXEC(ins) asm volatile(LOAD("zmm","vmovdqu64") K5 ins "\n\tvmovdqu64 %%zmm0,%[out]" \
 :[out]"=m"(v.r):[a]"m"(v.a),[b]"m"(v.b),[c]"m"(v.c):"eax","xmm0","xmm1","xmm2","memory")
#define KBLEND(op,T,cap) SIMD(op,zmm,cap,KEXEC(#op " %%zmm1,%%zmm0,%%zmm0%{%%k1%}");LANES(64,T,i==0||i==2?b:a))
KBLEND(vpblendmb,u8,avx512bw)
KBLEND(vpblendmw,u16,avx512bw)
KBLEND(vpblendmd,u32,avx512f)
KBLEND(vpblendmq,u64,avx512f)
KBLEND(vblendmps,u32,avx512f)
KBLEND(vblendmpd,u64,avx512f)
#define EXPAND_COMPRESS(ex,co,T) \
 SIMD(ex,zmm,avx512f,KEXEC(#ex " %%zmm1,%%zmm0%{%%k1%}%{z%}");LANES(64,T,i==0?b:i==2?v.b.get<T>(1):0)) \
 SIMD(co,zmm,avx512f,KEXEC(#co " %%zmm1,%%zmm0%{%%k1%}%{z%}");LANES(64,T,i==0?b:i==1?v.b.get<T>(2):0))
EXPAND_COMPRESS(vexpandps,vcompressps,u32)
EXPAND_COMPRESS(vexpandpd,vcompresspd,u64)
EXPAND_COMPRESS(vpexpandd,vpcompressd,u32)
EXPAND_COMPRESS(vpexpandq,vpcompressq,u64)
SIMD(vpbroadcastmb2q,zmm,avx512cd,KEXEC("vpbroadcastmb2q %%k1,%%zmm0");LANES(64,u64,5))
SIMD(vpbroadcastmw2d,zmm,avx512cd,KEXEC("vpbroadcastmw2d %%k1,%%zmm0");LANES(64,u32,5))
SIMD(vdbpsadbw,zmm,avx512bw,std::memset(v.a.data,edge?255:3,64);std::memset(v.b.data,1,64);ZV("vdbpsadbw $0,%%zmm1,%%zmm0,%%zmm0");LANES(64,u16,edge?1016:8))
