#pragma once
namespace arm_layout {
struct Mapping {
  size_t size;
  uint8_t *p;
  explicit Mapping(size_t length)
      : size(length), p(static_cast<uint8_t *>(mmap(nullptr, length, PROT_READ | PROT_WRITE,
                                                    MAP_PRIVATE | MAP_ANON, -1, 0))) {}
  ~Mapping() {
    if (p != MAP_FAILED)
      munmap(p, size);
  }
};

enum class Form { plain, post, wrap };

template <int channels, bool store, Form form>
__attribute__((noinline)) static uint8_t *transfer(uint8_t *base, uint8_t *planar) {
#define ARM_INTERLEAVE(regs, suffix, source, dest)                                                 \
  do {                                                                                             \
    if constexpr (store) {                                                                         \
      asm volatile(source "st" regs ", [%[base]]" suffix                                           \
                   : [base] "+&r"(base)                                                            \
                   : [plane] "r"(planar)                                                           \
                   : "v0", "v1", "v2", "v3", "v31", "memory");                                     \
    } else {                                                                                       \
      asm volatile("ld" regs ", [%[base]]" suffix "\n\t" dest                                      \
                   : [base] "+&r"(base)                                                            \
                   : [plane] "r"(planar)                                                           \
                   : "v0", "v1", "v2", "v3", "v31", "memory");                                     \
    }                                                                                              \
  } while (false)
#define ARM_COPY(op, reg, offset) op " q" #reg ", [%[plane], #" #offset "]\n\t"
#define ARM_PAIR(op, a, b) ARM_COPY(op, a, 0) ARM_COPY(op, b, 16)
#define ARM_TRIPLE(op, a, b, c) ARM_PAIR(op, a, b) ARM_COPY(op, c, 32)
#define ARM_QUAD(op, a, b, c, d) ARM_TRIPLE(op, a, b, c) ARM_COPY(op, d, 48)
#define ARM_LAYOUT(regs, bytes, copy, ...)                                                         \
  do {                                                                                             \
    if constexpr (form == Form::post) {                                                            \
      ARM_INTERLEAVE(regs, ", #" #bytes, copy("ldr", __VA_ARGS__), copy("str", __VA_ARGS__));      \
    } else {                                                                                       \
      ARM_INTERLEAVE(regs, "", copy("ldr", __VA_ARGS__), copy("str", __VA_ARGS__));                \
    }                                                                                              \
  } while (false)
  if constexpr (channels == 2) {
    if constexpr (form == Form::wrap)
      ARM_LAYOUT("2 {v31.16b, v0.16b}", 32, ARM_PAIR, 31, 0);
    else
      ARM_LAYOUT("2 {v0.16b, v1.16b}", 32, ARM_PAIR, 0, 1);
  } else if constexpr (channels == 3) {
    if constexpr (form == Form::wrap)
      ARM_LAYOUT("3 {v31.16b, v0.16b, v1.16b}", 48, ARM_TRIPLE, 31, 0, 1);
    else
      ARM_LAYOUT("3 {v0.16b, v1.16b, v2.16b}", 48, ARM_TRIPLE, 0, 1, 2);
  } else {
    if constexpr (form == Form::wrap)
      ARM_LAYOUT("4 {v31.16b, v0.16b, v1.16b, v2.16b}", 64, ARM_QUAD, 31, 0, 1, 2);
    else
      ARM_LAYOUT("4 {v0.16b, v1.16b, v2.16b, v3.16b}", 64, ARM_QUAD, 0, 1, 2, 3);
  }
#undef ARM_LAYOUT
#undef ARM_QUAD
#undef ARM_TRIPLE
#undef ARM_PAIR
#undef ARM_COPY
#undef ARM_INTERLEAVE
  return base;
}

template <int channels, bool store, Form form> static bool check(int displacement) {
  constexpr size_t bytes = channels * 16;
  constexpr uint8_t guard = 0xa5;
  long page = sysconf(_SC_PAGESIZE);
  if (page < 256 || static_cast<size_t>(page) > SIZE_MAX / 2) {
    fprintf(stderr, "invalid page size %ld", page);
    return false;
  }
  Mapping map(static_cast<size_t>(page) * 2);
  if (map.p == MAP_FAILED) {
    fprintf(stderr, "two-page mmap failed errno=%d", errno);
    return false;
  }
  auto *start = map.p + (displacement < 0 ? page + displacement : 64 + displacement);
  alignas(16) uint8_t buffer[bytes + 32];
  auto *plane = buffer + 16;
  memset(map.p, guard, map.size);
  memset(buffer, guard, sizeof(buffer));
  auto value = [](size_t channel, size_t lane) {
    return static_cast<uint8_t>(1 + channel * 16 + lane);
  };
  for (size_t ch = 0; ch < channels; ++ch)
    for (size_t lane = 0; lane < 16; ++lane) {
      volatile uint8_t *p = store ? plane + 16 * ch + lane : start + channels * lane + ch;
      *p = value(ch, lane);
    }
  auto *updated = transfer<channels, store, form>(start, plane);
  auto *expected_base = start + (form == Form::post ? bytes : 0);
  if (updated != expected_base) {
    fprintf(stderr, "base=%p expected=%p got=%p", static_cast<void *>(start),
            static_cast<void *>(expected_base), static_cast<void *>(updated));
    return false;
  }
  for (size_t i = 0; i < map.size; ++i) {
    auto offset = static_cast<ptrdiff_t>(i) - (start - map.p);
    bool inside = offset >= 0 && static_cast<size_t>(offset) < bytes;
    uint8_t expected = inside ? value(offset % channels, offset / channels) : guard;
    uint8_t got = static_cast<volatile uint8_t *>(map.p)[i];
    if (got != expected) {
      fprintf(stderr, "interleaved offset=%td page=%ld expected=%u got=%u", offset, page,
              unsigned(expected), unsigned(got));
      return false;
    }
  }
  for (size_t i = 0; i < sizeof(buffer); ++i) {
    uint8_t expected = i < 16 || i >= 16 + bytes ? guard : value((i - 16) / 16, (i - 16) % 16);
    uint8_t got = static_cast<volatile uint8_t *>(buffer)[i];
    if (got != expected) {
      fprintf(stderr, "planar offset=%td page=%ld expected=%u got=%u",
              static_cast<ptrdiff_t>(i) - 16, page, unsigned(expected), unsigned(got));
      return false;
    }
  }
  return true;
}
}
