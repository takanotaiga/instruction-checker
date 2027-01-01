#pragma once

#if defined(__x86_64__)
#include <immintrin.h>
#elif defined(__aarch64__)
#include <arm_neon.h>
#if defined(__linux__)
#include <asm/hwcap.h>
#include <sys/auxv.h>
#elif defined(__APPLE__)
#include <sys/sysctl.h>
#endif
#endif

namespace ic_simd {
// Keep inputs dynamic and ISA-specific instructions behind the worker's feature
// check.
inline volatile int seed = 3;

#if defined(__x86_64__)
__attribute__((noinline, target("sse2"))) inline bool sse2() {
  int out[4];
  auto v = _mm_setr_epi32(-4, 0, 2, 7);
  _mm_storeu_si128(reinterpret_cast<__m128i *>(out),
                   _mm_add_epi32(v, _mm_set1_epi32(seed)));
  return out[0] == -1 && out[1] == 3 && out[2] == 5 && out[3] == 10;
}

__attribute__((noinline, target("avx"))) inline bool avx() {
  double out[4];
  auto v = _mm256_setr_pd(-2, 0, 0.5, 4);
  _mm256_storeu_pd(out, _mm256_mul_pd(v, _mm256_set1_pd(seed)));
  return out[0] == -6 && out[1] == 0 && out[2] == 1.5 && out[3] == 12;
}

__attribute__((noinline, target("avx2"))) inline bool avx2() {
  int out[8];
  auto v = _mm256_setr_epi32(-4, -3, -2, -1, 0, 1, 2, 3);
  _mm256_storeu_si256(reinterpret_cast<__m256i *>(out),
                      _mm256_mullo_epi32(v, _mm256_set1_epi32(seed)));
  for (int i = 0; i < 8; ++i)
    if (out[i] != (i - 4) * 3)
      return false;
  return true;
}

__attribute__((noinline, target("fma"))) inline bool fma() {
  float out[4];
  auto v = _mm_setr_ps(1.5f, 0, -2, 4);
  _mm_storeu_ps(out, _mm_fmadd_ps(v, _mm_set1_ps(seed), _mm_set1_ps(1)));
  return out[0] == 5.5f && out[1] == 1 && out[2] == -5 && out[3] == 13;
}

__attribute__((noinline, target("avx512f"))) inline bool avx512f() {
  int out[16];
  auto v = _mm512_set1_epi32(seed);
  _mm512_storeu_si512(out, _mm512_maskz_add_epi32(0xa55a, v, v));
  for (int i = 0; i < 16; ++i)
    if (out[i] != ((0xa55a & (1 << i)) ? 6 : 0))
      return false;
  return true;
}
#elif defined(__aarch64__)
#if defined(__APPLE__)
inline bool optional(const char *name) {
  int value = 0;
  size_t size = sizeof(value);
  return sysctlbyname(name, &value, &size, nullptr, 0) == 0 && value != 0;
}
#endif
inline bool has_neon() {
#if defined(__linux__)
  return getauxval(AT_HWCAP) & HWCAP_ASIMD;
#elif defined(__APPLE__)
  return optional("hw.optional.neon");
#else
  return false;
#endif
}
inline bool has_dotprod() {
#if defined(__linux__) && defined(HWCAP_ASIMDDP)
  return getauxval(AT_HWCAP) & HWCAP_ASIMDDP;
#elif defined(__APPLE__)
  return optional("hw.optional.arm.FEAT_DotProd");
#else
  return false;
#endif
}
__attribute__((noinline)) inline bool neon() {
  int32_t in[] = {-4, 0, 2, 7}, out[4];
  vst1q_s32(out, vaddq_s32(vld1q_s32(in), vdupq_n_s32(seed)));
  return out[0] == -1 && out[1] == 3 && out[2] == 5 && out[3] == 10;
}

#if defined(__clang__)
__attribute__((noinline, target("dotprod")))
#else
__attribute__((noinline, target("arch=armv8.2-a+dotprod")))
#endif
inline bool
dotprod() {
  int8_t in[] = {-4, -3, -2, -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
  int32_t out[4];
  vst1q_s32(out, vdotq_s32(vdupq_n_s32(1), vld1q_s8(in), vdupq_n_s8(seed)));
  return out[0] == -29 && out[1] == 19 && out[2] == 67 && out[3] == 115;
}
#endif
} // namespace ic_simd
