#define SIMD_CASE(feature, available)                                          \
  {"simd." #feature, []() -> unsigned char {                                   \
     if (!(available)) return 13;                                              \
     return ic_simd::feature() ? 0 : 10;                                       \
   }},
#if defined(__x86_64__)
SIMD_CASE(sse2, __builtin_cpu_supports("sse2"))
SIMD_CASE(avx, __builtin_cpu_supports("avx"))
SIMD_CASE(avx2, __builtin_cpu_supports("avx2"))
SIMD_CASE(fma, __builtin_cpu_supports("fma") && __builtin_cpu_supports("avx"))
SIMD_CASE(avx512f, __builtin_cpu_supports("avx512f"))
#elif defined(__aarch64__)
SIMD_CASE(neon, ic_simd::has_neon())
SIMD_CASE(dotprod, ic_simd::has_neon() && ic_simd::has_dotprod())
#else
SKIP(simd.unsupported_arch)
#endif
#undef SIMD_CASE
