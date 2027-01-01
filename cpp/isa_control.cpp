#include "registry.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <iterator>

namespace isa_control {
using std::size_t;
#ifdef __x86_64__
namespace {
using U = std::uint64_t;
struct Test {
  const char *id;
  bool (*run)();
};
static bool value(U actual, U expected) {
  if (actual == expected)
    return true;
  std::fprintf(stderr, "actual=0x%llx expected=0x%llx\n",
               (unsigned long long)actual, (unsigned long long)expected);
  return false;
}
// All stack effects occur below the SysV red zone. The stack and frame
// pointers are restored inside a single asm statement with register operands.
#define BELOW_RED_ZONE "leaq -128(%%rsp),%%rsp\n\t"
#define RESTORE_RSP "leaq 128(%%rsp),%%rsp\n\t"
static bool near_pair() {
  U result;
  asm volatile(BELOW_RED_ZONE "xorq %0,%0\n\tcall 1f\n\taddq $5,%0\n\tjmp 2f\n"
                              "1:\tmovq $37,%0\n\tret\n2:\t" RESTORE_RSP
               : "=&r"(result)
               :
               : "memory", "cc");
  return value(result, 42);
}
static bool frame_pair() {
  U delta, restored;
  asm volatile(BELOW_RED_ZONE
               "movq %%rsp,%1\n\tenter $32,$0\n\tmovq %%rbp,%0\n\t"
               "subq %%rsp,%0\n\tleave\n\tsubq %%rsp,%1\n\t" RESTORE_RSP
               : "=&r"(delta), "=&r"(restored)
               :
               : "memory", "cc");
  return value(delta, 32) && value(restored, 0);
}
static bool stack_pair() {
  U x = 0x89abcdef01234567ULL, out;
  asm volatile(BELOW_RED_ZONE "pushq %1\n\tpopq %0\n\t" RESTORE_RSP
               : "=r"(out)
               : "r"(x)
               : "memory");
  return value(out, x);
}
template <bool wide, bool carry> bool flags_pair() {
  unsigned char out;
#define CHECK_FLAGS(set, save, reverse, restore)                               \
  asm volatile(BELOW_RED_ZONE set "\n\t" save "\n\t" reverse "\n\t" restore    \
                                  "\n\tsetc %0\n\t" RESTORE_RSP                \
               : "=q"(out)                                                     \
               :                                                               \
               : "memory", "cc")
  if constexpr (wide && carry)
    CHECK_FLAGS("stc", "pushfq", "clc", "popfq");
  if constexpr (wide && !carry)
    CHECK_FLAGS("clc", "pushfq", "stc", "popfq");
  if constexpr (!wide && carry)
    CHECK_FLAGS("stc", "pushfw", "clc", "popfw");
  if constexpr (!wide && !carry)
    CHECK_FLAGS("clc", "pushfw", "stc", "popfw");
#undef CHECK_FLAGS
  return value(out, carry);
}
#undef BELOW_RED_ZONE
#undef RESTORE_RSP

enum class Kind { copy, load, store, compare, scan };
template <class T, Kind k, bool second> bool string_case() {
  constexpr T first = T(0x8076543210fedcbaULL), last = T(0xfedcba9876543210ULL);
  std::array<T, 3> src{first, last, first},
      dst{first, second ? T(0) : last, first};
  T *si = &src[1], *di = &dst[1];
  T acc = second ? first : last;
  unsigned char zf = 0;
#define ONE_STRING(suffix)                                                     \
  if constexpr (k == Kind::copy)                                               \
    asm volatile("cld; movs" suffix : "+S"(si), "+D"(di) : : "memory", "cc");  \
  if constexpr (k == Kind::load)                                               \
    asm volatile("cld; lods" suffix : "+S"(si), "=a"(acc) : : "memory", "cc"); \
  if constexpr (k == Kind::store)                                              \
    asm volatile("cld; stos" suffix : "+D"(di) : "a"(acc) : "memory", "cc");   \
  if constexpr (k == Kind::compare)                                            \
    asm volatile("cld; cmps" suffix "; sete %0"                                \
                 : "=q"(zf), "+S"(si), "+D"(di)                                \
                 :                                                             \
                 : "memory", "cc");                                            \
  if constexpr (k == Kind::scan)                                               \
  asm volatile("cld; scas" suffix "; sete %0"                                  \
               : "=q"(zf), "+D"(di)                                            \
               : "a"(acc)                                                      \
               : "memory", "cc")
  if constexpr (sizeof(T) == 1) {
    ONE_STRING("b");
  }
  if constexpr (sizeof(T) == 2) {
    ONE_STRING("w");
  }
  if constexpr (sizeof(T) == 4) {
    ONE_STRING("l");
  }
  if constexpr (sizeof(T) == 8) {
    ONE_STRING("q");
  }
#undef ONE_STRING
  if constexpr (k == Kind::copy || k == Kind::load || k == Kind::compare)
    if (!value(reinterpret_cast<U>(si), reinterpret_cast<U>(&src[2])))
      return false;
  if constexpr (k != Kind::load)
    if (!value(reinterpret_cast<U>(di), reinterpret_cast<U>(&dst[2])))
      return false;
  if (!value(dst[0], first) || !value(dst[2], first))
    return false;
  if constexpr (k == Kind::load)
    return value(acc, last);
  if constexpr (k == Kind::copy)
    return value(dst[1], last);
  if constexpr (k == Kind::store)
    return value(dst[1], acc);
  return value(zf, !second);
}
#define ROW(id, ...) {"isa.x86_64." #id, __VA_ARGS__},
#define BRANCH(op, label, n, setup, taken, remaining)                          \
  ROW(op.rel8.label, [] {                                                      \
    U count = n, branch;                                                       \
    asm volatile("xorl %k0,%k0; " setup "; " #op                               \
                 " 1f; jmp 2f; 1: movl $1,%k0; 2:"                             \
                 : "=&r"(branch), "+c"(count)                                  \
                 :                                                             \
                 : "cc");                                                      \
    return value(branch, taken) && value(count, remaining);                    \
  })
#define FLAGS(op, wide)                                                        \
  ROW(op.stack.carry_set, flags_pair<wide, true>)                              \
  ROW(op.stack.carry_clear, flags_pair<wide, false>)
#define STRING_ROWS(suffix, T)                                                 \
  ROW(movs##suffix.memory.forward, string_case<T, Kind::copy, true>)           \
  ROW(lods##suffix.memory.forward, string_case<T, Kind::load, true>)           \
  ROW(stos##suffix.memory.forward, string_case<T, Kind::store, true>)          \
  ROW(cmps##suffix.memory.equal, string_case<T, Kind::compare, false>)         \
  ROW(cmps##suffix.memory.different, string_case<T, Kind::compare, true>)      \
  ROW(scas##suffix.memory.equal, string_case<T, Kind::scan, false>)            \
  ROW(scas##suffix.memory.different, string_case<T, Kind::scan, true>)
// clang-format off
const Test cases[] = {
    ROW(call.near.return_target, near_pair)
    ROW(ret.near.call_target, near_pair)
    ROW(enter.frame.reserve, frame_pair)
    ROW(leave.frame.restore, frame_pair)
    ROW(push.stack.u64, stack_pair)
    ROW(pop.stack.u64, stack_pair)
    FLAGS(pushf, false)
    FLAGS(popf, false)
    FLAGS(pushfq, true)
    FLAGS(popfq, true)
    ROW(jmp.relative.taken, [] {
      U v;
      asm volatile("xorq %0,%0; jmp 1f; incq %0; 1:" : "=&r"(v) : : "cc");
      return value(v, 0);
    })
    BRANCH(jecxz, upper_bits, 1ULL << 32, "nop", 1, 1ULL << 32)
    BRANCH(jecxz, nonzero, 1, "nop", 0, 1)
    BRANCH(jrcxz, zero, 0, "nop", 1, 0)
    BRANCH(jrcxz, upper_bits, 1ULL << 32, "nop", 0, 1ULL << 32)
    BRANCH(loop, wrap, 0, "nop", 1, ~U(0))
    BRANCH(loop, one, 1, "nop", 0, 0)
    BRANCH(loop, two, 2, "nop", 1, 1)
    BRANCH(loope, zf_set, 2, "nop", 1, 1)
    BRANCH(loope, zf_clear, 2, "cmpq $0,%%rcx", 0, 1)
    BRANCH(loope, one, 1, "nop", 0, 0)
    BRANCH(loopne, zf_set, 2, "nop", 0, 1)
    BRANCH(loopne, zf_clear, 2, "cmpq $0,%%rcx", 1, 1)
    BRANCH(loopne, one, 1, "cmpq $0,%%rcx", 0, 0)
    ROW(xlat.table.index_255, [] {
      std::array<unsigned char, 256> table{};
      table[255] = 0xa5;
      unsigned char index = 255;
      asm volatile("xlatb" : "+a"(index) : "b"(table.data()) : "memory");
      return value(index, 0xa5);
    })
    STRING_ROWS(b, std::uint8_t)
    STRING_ROWS(w, std::uint16_t)
    STRING_ROWS(d, std::uint32_t)
    STRING_ROWS(q, std::uint64_t)
};
// clang-format on
#undef FLAGS
#undef BRANCH
#undef STRING_ROWS
#undef ROW
} // namespace
size_t count() { return std::size(cases); }
const char *name(size_t i) { return i < count() ? cases[i].id : nullptr; }
unsigned char run(size_t i) {
  return i < count() ? (cases[i].run() ? 0 : 10) : 2;
}
#else
size_t count() { return 0; }
const char *name(size_t) { return nullptr; }
unsigned char run(size_t) { return 2; }
#endif
} // namespace isa_control
EXPORT_SUITE(isa_control);
