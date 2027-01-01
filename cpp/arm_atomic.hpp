#pragma once
namespace arm_atomic {
enum class Op { exclusive, acquire_release, ldadd, cas, casp };
struct alignas(16) Pair {
  uint64_t lo, hi;
};
static_assert(sizeof(Pair) == 16 && alignof(Pair) == 16);

// Once the threads start, only the assembly blocks below access this storage.
// Each instruction sequence has a memory clobber. The parent initializes both
// words before launching workers and reads them only after joining all workers.
template <bool Ordered> static bool exclusive(Pair *p, uint64_t &old) {
  uint64_t next;
  unsigned status;
#define IC_EXCLUSIVE(load, store)                                              \
  asm volatile(load " %x0, [%3]\n\t"                                           \
                    "add %x1, %x0, #1\n\t" store " %w2, %x1, [%3]"             \
               : "=&r"(old), "=&r"(next), "=&r"(status)                        \
               : "r"(p)                                                        \
               : "memory")
  if constexpr (Ordered)
    IC_EXCLUSIVE("ldaxr", "stlxr");
  else
    IC_EXCLUSIVE("ldxr", "stxr");
#undef IC_EXCLUSIVE
  return status == 0;
}

ISA(ARM_LSE) static uint64_t add(Pair *p) {
  uint64_t old;
  asm volatile("ldadd %x2, %x0, [%1]"
               : "=&r"(old)
               : "r"(p), "r"(uint64_t{1})
               : "memory");
  return old;
}

ISA(ARM_LSE) static uint64_t cas(Pair *p, uint64_t compare, uint64_t desired) {
  asm volatile("cas %x0, %x2, [%1]"
               : "+&r"(compare)
               : "r"(p), "r"(desired)
               : "memory");
  return compare;
}

ISA(ARM_LSE) static Pair casp(Pair *p, Pair compare, Pair desired) {
  Pair observed;
  // CASP requires two consecutive even/odd register pairs.
  asm volatile("mov x0, %x3\n\t"
               "mov x1, %x4\n\t"
               "mov x2, %x5\n\t"
               "mov x3, %x6\n\t"
               "casp x0, x1, x2, x3, [%2]\n\t"
               "mov %x0, x0\n\t"
               "mov %x1, x1"
               : "=&r"(observed.lo), "=&r"(observed.hi)
               : "r"(p), "r"(compare.lo), "r"(compare.hi), "r"(desired.lo),
                 "r"(desired.hi)
               : "x0", "x1", "x2", "x3", "memory");
  return observed;
}

static bool same(Pair a, Pair b) { return a.lo == b.lo && a.hi == b.hi; }
static bool compare_exchange(Op op, bool match, bool high_mismatch = false) {
  constexpr Pair initial{0x8123456789abcdefULL, 0x1188229944667733ULL};
  constexpr Pair desired{0x7643210abcdeff00ULL, 0xffffeeee44443333ULL};
  Pair cell = initial, expected = initial;
  if (!match) {
    if (high_mismatch)
      expected.hi ^= 1;
    else
      expected.lo ^= 1;
  }
  Pair observed = op == Op::casp
                      ? casp(&cell, expected, desired)
                      : Pair{cas(&cell, expected.lo, desired.lo), initial.hi};
  Pair after = match ? desired : initial;
  if (op == Op::cas)
    after.hi = initial.hi;
  if (same(observed, initial) && same(cell, after))
    return true;
  std::fprintf(stderr,
               "compare=%llx:%llx expected old=%llx:%llx mem=%llx:%llx "
               "observed old=%llx:%llx mem=%llx:%llx\n",
               (unsigned long long)expected.lo, (unsigned long long)expected.hi,
               (unsigned long long)initial.lo, (unsigned long long)initial.hi,
               (unsigned long long)after.lo, (unsigned long long)after.hi,
               (unsigned long long)observed.lo, (unsigned long long)observed.hi,
               (unsigned long long)cell.lo, (unsigned long long)cell.hi);
  return false;
}

using Clock = std::chrono::steady_clock;
struct Outcome {
  const char *error = nullptr;
  uint64_t old = 0;
  uint64_t high = 0;
};
constexpr unsigned max_attempts = 65536;

template <Op O>
static Outcome increment(Pair *p, uint64_t guess, Clock::time_point deadline) {
  for (unsigned attempt = 0; attempt < max_attempts; ++attempt) {
    if ((attempt % 64) == 0 && Clock::now() >= deadline)
      return {"deadline exceeded", guess};
    if constexpr (O == Op::ldadd) {
      return {nullptr, add(p)};
    } else if constexpr (O == Op::cas) {
      uint64_t seen = cas(p, guess, guess + 1);
      if (seen == guess)
        return {nullptr, seen};
      guess = seen;
    } else if constexpr (O == Op::casp) {
      Pair seen = casp(p, {guess, ~guess}, {guess + 1, ~(guess + 1)});
      if (seen.hi != ~seen.lo)
        return {"inconsistent CASP pair", seen.lo, seen.hi};
      if (seen.lo == guess)
        return {nullptr, seen.lo};
      guess = seen.lo;
    } else {
      uint64_t old;
      if (exclusive < O == Op::acquire_release > (p, old))
        return {nullptr, old};
    }
  }
  return {"retry limit exceeded", guess};
}

template <Op O> static bool single() {
  Pair cell{UINT64_MAX, 0};
  auto result =
      increment<O>(&cell, UINT64_MAX, Clock::now() + std::chrono::seconds(2));
  if (!result.error && result.old == UINT64_MAX && same(cell, {0, 0}))
    return true;
  std::fprintf(stderr,
               "%s expected old=ffffffffffffffff mem=0:0 observed old=%llx "
               "mem=%llx:%llx\n",
               result.error ? result.error : "wraparound mismatch",
               (unsigned long long)result.old, (unsigned long long)cell.lo,
               (unsigned long long)cell.hi);
  return false;
}

template <Op O> static bool contended() {
  constexpr size_t workers = 4, per_thread = 1024, count = workers * per_thread;
  alignas(128) Pair cell{0, UINT64_MAX};
  std::vector<uint64_t> tickets(count);
  std::array<Outcome, workers> results{};
  std::barrier start(workers);
  const auto deadline = Clock::now() + std::chrono::seconds(2);
  std::array<std::thread, workers> pool;
  size_t launched = 0;
  try {
    for (; launched < workers; ++launched) {
      pool[launched] = std::thread([&, id = launched] {
        uint64_t guess = 0;
        start.arrive_and_wait();
        for (size_t i = 0; i < per_thread; ++i) {
          auto result = increment<O>(&cell, guess, deadline);
          if (result.error) {
            results[id] = result;
            return;
          }
          tickets[id * per_thread + i] = result.old;
          guess = result.old + 1;
        }
      });
    }
  } catch (...) {
    for (size_t i = launched; i < workers; ++i)
      start.arrive_and_drop();
    for (size_t i = 0; i < launched; ++i)
      pool[i].join();
    throw;
  }
  for (auto &t : pool)
    t.join();
  for (auto result : results)
    if (result.error) {
      std::fprintf(stderr, "%s observed=%llx:%llx\n", result.error,
                   (unsigned long long)result.old,
                   (unsigned long long)result.high);
      return false;
    }
  Pair final{count, O == Op::casp ? ~uint64_t(count) : UINT64_MAX};
  if (!same(final, cell)) {
    std::fprintf(stderr, "expected final=%llx:%llx observed=%llx:%llx\n",
                 (unsigned long long) final.lo, (unsigned long long) final.hi,
                 (unsigned long long)cell.lo, (unsigned long long)cell.hi);
    return false;
  }
  std::sort(tickets.begin(), tickets.end());
  for (size_t i = 0; i < count; ++i)
    if (tickets[i] != i) {
      std::fprintf(stderr, "sorted old values expected=%zu observed=%llu\n", i,
                   (unsigned long long)tickets[i]);
      return false;
    }
  return true;
}
} // namespace arm_atomic
