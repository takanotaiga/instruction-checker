// Separate reproducer. Use the CPU's own CMP in both directions as controls.
// No Rust, C++ test registry, or emulated expected flag computation.
#include <cstdint>
#include <cstdio>
#if !defined(__x86_64__)
#error Build this control as x86_64
#endif
struct Snapshot {
  uint64_t accumulator, memory, flags;
};
#define OBSERVE(name, insn)                                                    \
  static Snapshot name(uint64_t a, uint64_t memory, uint64_t src) {            \
    uint64_t flags;                                                            \
    asm volatile(insn "\n\tlea -128(%%rsp),%%rsp\n\tpushfq\n\tpopq %0\n\tlea " \
                      "128(%%rsp),%%rsp"                                       \
                 : "=&r"(flags), "+a"(a), "+m"(memory)                         \
                 : "c"(src)                                                    \
                 : "cc", "memory");                                            \
    return {a, memory, flags & 0x8d5};                                         \
  }
OBSERVE(forward_cmp, "cmpq %2, %1")
OBSERVE(reverse_cmp, "cmpq %1, %2")
OBSERVE(plain, "cmpxchgq %%rcx, %2")
OBSERVE(locked, "lock cmpxchgq %%rcx, %2")
int main() {
  const Snapshot f = forward_cmp(1, 3, 5), r = reverse_cmp(1, 3, 5),
                 p = plain(1, 3, 5), l = locked(1, 3, 5);
  std::printf("RAX=1 mem=3 RCX=5 | CMP(1-3)=%03x CMP(3-1)=%03x CMPXCHG=%03x "
              "LOCK CMPXCHG=%03x\n",
              unsigned(f.flags), unsigned(r.flags), unsigned(p.flags),
              unsigned(l.flags));
  return !(f.flags != r.flags && p.flags == f.flags && l.flags == f.flags &&
           p.accumulator == 3 && l.accumulator == 3 && p.memory == 3 &&
           l.memory == 3);
}
