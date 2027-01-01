SIMD(emms.mmx.tags,Area a{};asm volatile("pxor %%mm0,%%mm0; emms; fxsave64 %0":"=m"(a)::"mm0","memory");return a.bytes[4]==0?0:10;)
SIMD(movntq.mmx.store,alignas(64) uint64_t buffer=0;uint64_t v=0x821523ff87650013ULL;asm volatile("movq %1,%%mm0; movntq %%mm0,%0; sfence; emms":"=m"(buffer):"m"(v):"mm0","memory");return buffer==v?0:10;)
#define TO_PI(op,T) SIMD(op.mmx.exact,alignas(16) T v[4]{T(first),T(-second)};int32_t pair[2];asm volatile(#op " %1,%%mm0; movq %%mm0,%0; emms":"=m"(pair):"m"(v):"mm0","memory");return pair[0]==8&&pair[1]==-2?0:10;)
#define FROM_PI(op,T) SIMD(op.mmx.exact,int32_t v[2]{8,-2};alignas(16) T out[4]{};asm volatile("movq %1,%%mm1; " #op " %%mm1,%%xmm1; movups %%xmm1,%0; emms":"=m"(out):"m"(v):"mm1","xmm1","memory");return out[0]==8&&out[1]==-2?0:10;)
TO_PI(cvtpd2pi,double)
TO_PI(cvttpd2pi,double)
TO_PI(cvtps2pi,float)
TO_PI(cvttps2pi,float)
FROM_PI(cvtpi2pd,double)
FROM_PI(cvtpi2ps,float)
#define ZERO(op,all) SIMD(op.ymm.upper,if(!__builtin_cpu_supports("avx"))return 13;alignas(32) uint64_t a[4]={1,2,3,4},b[4];asm volatile("vmovdqu %1,%%ymm0; " #op "; vmovdqu %%ymm0,%0":"=m"(b):"m"(a):"memory","xmm0","xmm1","xmm2","xmm3","xmm4","xmm5","xmm6","xmm7","xmm8","xmm9","xmm10","xmm11","xmm12","xmm13","xmm14","xmm15");return b[0]==(all?0:1)&&b[1]==(all?0:2)&&!b[2]&&!b[3]?0:10;)
ZERO(vzeroupper,false)
ZERO(vzeroall,true)
#define GATHER(op,Idx,T) SIMD(op.avx2.reversed,if(!__builtin_cpu_supports("avx2"))return 13; \
 alignas(32) Idx index[8]={5,1,3,2};alignas(32) T data[8]{7,13,22,39,41,53,67,79},out[8]{}; \
 asm volatile("vmovdqu %1,%%xmm1; vpcmpeqd %%xmm2,%%xmm2,%%xmm2; " #op " %%xmm2,(%2,%%xmm1,%c3),%%xmm0; vmovdqu %%xmm0,%0; vzeroupper" \
 :"=m"(out):"m"(index),"r"(data),"i"(sizeof(T)):"xmm0","xmm1","xmm2","memory"); \
 constexpr size_t n=sizeof(Idx)==8||sizeof(T)==8?2:4;for(size_t j=0;j<n;++j)if(out[j]!=data[index[j]])return 10;return 0;)
GATHER(vgatherdpd,int32_t,double)
GATHER(vgatherdps,int32_t,float)
GATHER(vgatherqpd,int64_t,double)
GATHER(vgatherqps,int64_t,float)
GATHER(vpgatherdd,int32_t,int32_t)
GATHER(vpgatherdq,int32_t,int64_t)
GATHER(vpgatherqd,int64_t,int32_t)
GATHER(vpgatherqq,int64_t,int64_t)
#define SCATTER(op,Idx,T,idxreg,reg,iload,load) SIMD(op.avx512.mask,if(!__builtin_cpu_supports("avx512f"))return 13; \
 alignas(64) Idx index[16]={5,1,3,2};alignas(64) T data[16]{7,13,22,39},out[16]{}; \
 asm volatile(#iload " %0,%%" #idxreg "1; " #load " %1,%%" #reg "0; kmovw %k3,%%k1; " #op " %%" #reg "0,(%2,%%" #idxreg "1,%c4)%{%%k1%}; vzeroupper" \
 ::"m"(index),"m"(data),"r"(out),"r"(15),"i"(sizeof(T)):"xmm0","xmm1","memory"); \
 for(size_t j=0;j<16;++j){T wanted{};for(size_t k=0;k<4;++k)if(size_t(index[k])==j)wanted=data[k];if(out[j]!=wanted)return 10;}return 0;)
SCATTER(vscatterdpd,int32_t,double,ymm,zmm,vmovdqu,vmovdqu64)
SCATTER(vscatterdps,int32_t,float,zmm,zmm,vmovdqu64,vmovdqu64)
SCATTER(vscatterqpd,int64_t,double,zmm,zmm,vmovdqu64,vmovdqu64)
SCATTER(vscatterqps,int64_t,float,zmm,ymm,vmovdqu64,vmovdqu)
SCATTER(vpscatterdd,int32_t,int32_t,zmm,zmm,vmovdqu64,vmovdqu64)
SCATTER(vpscatterdq,int32_t,int64_t,ymm,zmm,vmovdqu,vmovdqu64)
SCATTER(vpscatterqd,int64_t,int32_t,zmm,ymm,vmovdqu64,vmovdqu)
SCATTER(vpscatterqq,int64_t,int64_t,zmm,zmm,vmovdqu64,vmovdqu64)
