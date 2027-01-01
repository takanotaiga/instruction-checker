#include "registry.hpp"
#include "simd.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <barrier>
#include <bit>
#include <limits>
#include <thread>
#include <vector>
#include <cerrno>
#include <cmath>
#include <chrono>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/uio.h>
#include <sys/utsname.h>
#include <time.h>
#include <unistd.h>
#ifdef __linux__
#include <sys/epoll.h>
#include <sys/prctl.h>
#include <sys/eventfd.h>
#include <sys/timerfd.h>
#elif defined(__APPLE__)
#include <mach/mach_time.h>
#include <sys/event.h>
#endif
#ifdef __x86_64__
#include <cpuid.h>
#elif defined(__aarch64__)
#include <arm_acle.h>
#if defined(__linux__) && __has_include(<arm_sve.h>)
#include <arm_sve.h>
#define IC_HAS_SVE
#endif
#endif

namespace platform {
using ic_simd::seed;
struct Entry {
  const char *id;
  unsigned char (*fn)();
};
struct Fds {
  int fd[2]{-1, -1};
  ~Fds() {
    for (auto n : fd)
      if (n >= 0)
        close(n);
  }
};
struct Page {
  size_t bytes = static_cast<size_t>(sysconf(_SC_PAGESIZE));
  void *ptr = mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
  ~Page() {
    if (ptr != MAP_FAILED)
      munmap(ptr, bytes);
  }
};
static volatile sig_atomic_t notified = 0;
static void notify(int s) { notified = s; }
static bool clock_works(clockid_t id) {
  timespec a{}, b{};
  if (clock_gettime(id, &a) || clock_gettime(id, &b))
    return false;
  return b.tv_nsec >= 0 && b.tv_nsec < 1000000000 &&
         (a.tv_sec < b.tv_sec || (a.tv_sec == b.tv_sec && a.tv_nsec <= b.tv_nsec));
}
static bool pipe_ready(int fds[2]) { return pipe(fds) == 0 && write(fds[1], "x", 1) == 1; }
// The CRC instructions on both architectures implement a single unfinalized
// CRC32C update. Use a scalar reference independent of the intrinsic.
static uint32_t crc_reference(uint32_t x) {
  for (int i = 0; i < 32; i++)
    x = (x >> 1) ^ ((x & 1) ? 0x82f63b78U : 0U);
  return x;
}
#define ISA(features) __attribute__((target(features), noinline))
#if defined(__x86_64__)
ISA("ssse3") static bool shuffle() {
  auto v = _mm_setr_epi8(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
  auto r = _mm_shuffle_epi8(v, _mm_set1_epi8(static_cast<char>(seed)));
  return _mm_movemask_epi8(_mm_cmpeq_epi8(r, _mm_set1_epi8(3))) == 0xffff;
}
ISA("sse4.1") static bool blend() {
  auto r = _mm_blend_epi16(_mm_set1_epi16(7), _mm_set1_epi16(seed), 0x55);
  return _mm_extract_epi16(r, 0) == 3 && _mm_extract_epi16(r, 1) == 7;
}
ISA("sse4.2") static bool crc() {
  uint32_t x = seed;
  return _mm_crc32_u32(0, x) == crc_reference(x);
}
ISA("popcnt") static bool popcount() { return _mm_popcnt_u64(uint64_t(seed) << 60) == 2; }
// At -O0 the intrinsic can become a NEG/AND sequence instead of BLSI.
ISA("bmi") static bool lowest() {
  unsigned out;
  asm volatile("blsi %1, %0" : "=r"(out) : "r"(unsigned(seed) << 5) : "cc");
  return out == 32;
}
ISA("bmi2") static bool deposit() { return _pdep_u32(seed, 0x55) == 5; }
ISA("bmi2") static bool extract() { return _pext_u32(seed << 2, 0x55) == 2; }
ISA("avx2") static bool saturate() {
  auto r = _mm256_adds_epu8(_mm256_set1_epi8(-2), _mm256_set1_epi8(seed));
  return _mm256_movemask_epi8(_mm256_cmpeq_epi8(r, _mm256_set1_epi8(-1))) == -1;
}
ISA("avx2") static bool gather() {
  int a[] = {0, 1, 2, 3, 4, 5, 6, 7};
  a[3] = seed;
  auto r = _mm256_i32gather_epi32(a, _mm256_setr_epi32(7, 6, 5, 4, 3, 2, 1, 0), 4);
  int b[8];
  _mm256_storeu_si256(reinterpret_cast<__m256i *>(b), r);
  for (int i = 0; i < 8; ++i)
    if (b[i] != 7 - i)
      return false;
  return true;
}
ISA("avx512bw") static bool add16() {
  auto r = _mm512_add_epi16(_mm512_set1_epi16(seed), _mm512_set1_epi16(5));
  return _mm512_cmpeq_epi16_mask(r, _mm512_set1_epi16(8)) == UINT32_MAX;
}
ISA("avx512dq") static bool multiply64() {
  auto r = _mm512_mullo_epi64(_mm512_set1_epi64(1LL << 34), _mm512_set1_epi64(seed));
  return _mm512_cmpeq_epi64_mask(r, _mm512_set1_epi64(3LL << 34)) == 255;
}
#elif defined(__aarch64__)
using ic_simd::has_neon;
#ifdef __APPLE__
#define ARM_CAP(id, flag) ic_simd::optional("hw.optional.arm.FEAT_" #id)
#else
#define ARM_CAP(id, flag) ((getauxval(AT_HWCAP) & HWCAP_##flag) != 0)
#endif
#ifdef __clang__
#define ARM_CRC "crc"
#define ARM_LSE "lse"
#define ARM_FP16 "fullfp16"
#else
#define ARM_CRC "arch=armv8-a+crc"
#define ARM_LSE "arch=armv8.1-a+lse"
#define ARM_FP16 "arch=armv8.2-a+fp16"
#endif
ISA(ARM_CRC) static bool crc() {
  uint32_t x = seed;
  return __crc32cw(0, x) == crc_reference(x);
}
ISA(ARM_LSE) static bool atomic_add() {
  uint32_t mem = 7, old, delta = seed;
  asm volatile("ldaddal %w2, %w0, [%1]" : "=&r"(old) : "r"(&mem), "r"(delta) : "memory");
  return old == 7 && mem == 10;
}
ISA(ARM_FP16) static bool half_add() {
  auto r = vaddq_f16(vdupq_n_f16(seed), vdupq_n_f16(0.5f));
  return vgetq_lane_f16(r, 3) == 3.5f;
}
#ifdef IC_HAS_SVE
ISA("arch=armv8.2-a+sve") static bool sve_add() {
  auto mask = svptrue_b32();
  auto sum = svadd_n_s32_x(mask, svdup_s32(seed), 7);
  return svcntp_b32(mask, svcmpeq_n_s32(mask, sum, 10)) == svcntw();
}
#endif
#endif
#define RUN(id, ...) {#id, []() -> unsigned char { return (__VA_ARGS__)() ? 0 : 10; }}
#define EXT(id, cap, fn)                                                                           \
  {#id, []() -> unsigned char {                                                                    \
     if (!(cap))                                                                                   \
       return 13;                                                                                  \
     return fn() ? 0 : 10;                                                                         \
   }}
#if defined(__linux__) && defined(__x86_64__)
#include "x86_time.hpp"
#endif
#ifdef __x86_64__
#include "x86_bits.hpp"
#elif defined(__aarch64__)
#include "arm_atomic.hpp"
#include "arm_layout.hpp"
#include "arm_flags.hpp"
#include "arm_fp.hpp"
#endif
const Entry tests[] = {
#ifdef __x86_64__
#include "x86_bits.inc"
#elif defined(__aarch64__)
#include "arm_atomic.inc"
#include "arm_layout.inc"
#include "arm_flags.inc"
#include "arm_fp.inc"
#endif
#if defined(__linux__) && defined(__x86_64__)
    {"cpu.x86.tsc.cpuid",tsc::capabilities},
    {"cpu.x86.tsc.frequency",tsc::frequency},
    {"cpu.x86.tsc.rdtsc.migrate",tsc::migrate<false>},
    {"cpu.x86.tsc.rdtscp.migrate",tsc::migrate<true>},
#endif
#ifdef __x86_64__
#define X86(id, cap, fn) EXT(id, __builtin_cpu_supports(cap), fn)
    RUN(cpu.x86.cpuid.vendor,
        []() -> bool {
          unsigned a, b, c, d;
          __cpuid(0, a, b, c, d);
          return a > 0 && (b | c | d) != 0;
        }),
    RUN(cpu.x86.bswap.u64,
        []() -> bool {
          uint64_t x = seed;
          asm volatile("bswap %0" : "+r"(x));
          return x == (3ULL << 56);
        }),
    RUN(cpu.x86.sfence.store,
        []() -> bool {
          volatile int x = seed;
          _mm_sfence();
          return x == 3;
        }),
    RUN(cpu.x86.mfence.store,
        []() -> bool {
          volatile int x = seed;
          _mm_mfence();
          return x == 3;
        }),
    X86(cpu.x86.popcnt.high_bits, "popcnt", popcount),
    X86(cpu.x86.bmi1.blsi, "bmi", lowest),
    X86(cpu.x86.bmi2.pdep, "bmi2", deposit),
    X86(cpu.x86.bmi2.pext, "bmi2", extract),
    X86(cpu.x86.sse42.crc32c, "sse4.2", crc),
    X86(simd.ssse3.shuffle.bytes, "ssse3", shuffle),
    X86(simd.sse41.blend.i16, "sse4.1", blend),
    X86(simd.avx2.saturating_add.u8, "avx2", saturate),
    X86(simd.avx2.gather.i32, "avx2", gather),
    X86(simd.avx512bw.add.i16, "avx512bw", add16),
    X86(simd.avx512dq.multiply.i64, "avx512dq", multiply64),
#undef X86
#elif defined(__aarch64__)
    RUN(cpu.arm64.rev.u64,
        []() -> bool {
          uint64_t x = seed, y;
          asm volatile("rev %0, %1" : "=r"(y) : "r"(x));
          return y == (3ULL << 56);
        }),
    RUN(cpu.arm64.rbit.u32,
        []() -> bool {
          uint32_t x = seed, y;
          asm volatile("rbit %w0, %w1" : "=r"(y) : "r"(x));
          return y == 0xc0000000U;
        }),
    RUN(cpu.arm64.clz.u64,
        []() -> bool {
          uint64_t x = seed, y;
          asm volatile("clz %0, %1" : "=r"(y) : "r"(x));
          return y == 62;
        }),
    RUN(cpu.arm64.dmb.ish,
        []() -> bool {
          volatile int x = seed;
          asm volatile("dmb ish" ::: "memory");
          return x == 3;
        }),
    RUN(cpu.arm64.ldar_stlr.roundtrip,
        []() -> bool {
          uint32_t x = seed, y = 0, z;
          asm volatile("stlr %w2, [%1]\n\tldar %w0, [%1]" : "=&r"(z) : "r"(&y), "r"(x) : "memory");
          return z == 3 && y == 3;
        }),
    EXT(cpu.arm64.lse.ldaddal, ARM_CAP(LSE, ATOMICS), atomic_add),
    EXT(cpu.arm64.crc32c.word, ARM_CAP(CRC32, CRC32), crc),
    EXT(simd.neon.fp16.add, ARM_CAP(FP16, ASIMDHP), half_add),
    RUN(simd.neon.saturating_add.u8,
        []() -> bool {
          auto r = vqaddq_u8(vdupq_n_u8(254), vdupq_n_u8(seed));
          return vminvq_u8(r) == 255;
        }),
    RUN(simd.neon.widen_multiply.i16,
        []() -> bool {
          auto r = vmull_s16(vdup_n_s16(-7), vdup_n_s16(seed));
          return vaddvq_s32(r) == -84;
        }),
    RUN(simd.neon.fma.f32,
        []() -> bool {
          auto r = vfmaq_f32(vdupq_n_f32(1), vdupq_n_f32(seed), vdupq_n_f32(0.5f));
          return vgetq_lane_f32(r, 3) == 2.5f;
        }),
    RUN(simd.neon.tbl.lookup,
        []() -> bool {
          uint8_t a[16]{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
          auto r = vqtbl1q_u8(vld1q_u8(a), vdupq_n_u8(seed));
          return vminvq_u8(r) == 3 && vmaxvq_u8(r) == 3;
        }),
    RUN(simd.neon.unaligned.load_store,
        []() -> bool {
          uint8_t a[18]{};
          a[1] = seed;
          vst1q_u8(a + 2, vld1q_u8(a + 1));
          return a[2] == 3 && a[3] == 0;
        }),
#ifdef IC_HAS_SVE
    EXT(simd.sve.add.i32, ARM_CAP(SVE, SVE), sve_add),
#endif
#endif
#include "os.inc"
};
size_t count() { return std::size(tests); }
const char *name(size_t i) { return tests[i].id; }
unsigned char run(size_t i) { return tests[i].fn(); }
} // namespace platform
EXPORT_SUITE(platform);
