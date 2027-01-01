// Linux x86-64 only. The calling worker has no other threads and exits after
// this probe. sched_setaffinity(0,...) changes only this worker's affinity.
namespace tsc {
struct Info {
  bool tsc = false, invariant = false, rdtscp = false;
  unsigned denominator = 0, numerator = 0, crystal = 0;
  Info() {
    unsigned a, b, c, d;
    if (__get_cpuid(1, &a, &b, &c, &d))
      tsc = d & (1U << 4);
    if (__get_cpuid(0x80000001, &a, &b, &c, &d))
      rdtscp = d & (1U << 27);
    if (__get_cpuid(0x80000007, &a, &b, &c, &d))
      invariant = d & (1U << 8);
    if (__get_cpuid(0x15, &a, &b, &c, &d)) {
      denominator = a;
      numerator = b;
      crystal = c;
    }
  }
};
static unsigned char capabilities() {
  Info f;
  std::fprintf(stderr, "TSC=%d invariant=%d RDTSCP=%d", int(f.tsc), int(f.invariant),
               int(f.rdtscp));
  return 0;
}
static unsigned char frequency() {
  Info f;
  std::fprintf(stderr, "CPUID.15 denominator=%u numerator=%u crystal_Hz=%u", f.denominator,
               f.numerator, f.crystal);
  if (!f.denominator || !f.numerator || !f.crystal)
    return 14;
  auto hz = (uint64_t(f.crystal) * f.numerator) / f.denominator;
  std::fprintf(stderr, " TSC_Hz=%llu", static_cast<unsigned long long>(hz));
  return hz ? 0 : 10;
}
template <bool serial> static uint64_t sample() {
  unsigned hi, lo;
  if constexpr (serial) {
    unsigned aux;
    asm volatile("lfence; rdtscp; lfence" : "=a"(lo), "=d"(hi), "=c"(aux)::"memory");
  } else {
    asm volatile("lfence; rdtsc; lfence" : "=a"(lo), "=d"(hi)::"memory");
  }
  return (uint64_t(hi) << 32) | lo;
}
struct Mask {
  cpu_set_t *data = nullptr;
  size_t bytes = 0;
  ~Mask() {
    if (data)
      CPU_FREE(data);
  }
  bool read() {
    for (int n = CPU_SETSIZE; n <= (1 << 20); n *= 2) {
      bytes = CPU_ALLOC_SIZE(n);
      data = CPU_ALLOC(n);
      if (!data)
        return false;
      CPU_ZERO_S(bytes, data);
      if (sched_getaffinity(0, bytes, data) == 0)
        return true;
      int err = errno;
      CPU_FREE(data);
      data = nullptr;
      if (err != EINVAL) {
        errno = err;
        return false;
      }
    }
    errno = EOVERFLOW;
    return false;
  }
};
template <bool serial> static unsigned char migrate() {
  Info f;
  if (!f.tsc || (serial && !f.rdtscp))
    return 13;
  int mode = 0;
  if (prctl(PR_GET_TSC, &mode) == 0 && mode == PR_TSC_SIGSEGV) {
    std::fprintf(stderr, "TSC disabled for this process");
    return 14;
  }
  Mask allowed;
  if (!allowed.read()) {
    std::fprintf(stderr, "sched_getaffinity errno=%d", errno);
    return 14;
  }
  std::vector<int> cpus;
  for (size_t i = 0; i < allowed.bytes * 8; ++i)
    if (CPU_ISSET_S(i, allowed.bytes, allowed.data))
      cpus.push_back(static_cast<int>(i));
  if (cpus.size() < 2) {
    std::fprintf(stderr, "only %zu allowed CPU", cpus.size());
    return 14;
  }
  // Bound the default test on large machines, including the endpoints of the set.
  const size_t samples = std::min<size_t>(cpus.size(), 8);
  Mask single;
  single.bytes = allowed.bytes;
  single.data = CPU_ALLOC(allowed.bytes * 8);
  if (!single.data)
    return 10;
  uint64_t previous = 0;
  int from = -1;
  unsigned equal = 0;
  for (size_t i = 0; i <= samples; ++i) {
    int to = cpus[i == samples ? 0 : i * (cpus.size() - 1) / (samples - 1)];
    CPU_ZERO_S(single.bytes, single.data);
    CPU_SET_S(to, single.bytes, single.data);
    if (sched_setaffinity(0, single.bytes, single.data) != 0) {
      std::fprintf(stderr, "sched_setaffinity cpu=%d errno=%d", to, errno);
      return 14;
    }
    int actual = sched_getcpu();
    if (actual != to) {
      std::fprintf(stderr, "requested=%d actual=%d", to, actual);
      return 10;
    }
    uint64_t current = sample<serial>();
    if (i && current < previous) {
      std::fprintf(stderr, "backward CPU %d to %d before=%llu after=%llu", from, to,
                   static_cast<unsigned long long>(previous),
                   static_cast<unsigned long long>(current));
      return 10;
    }
    if (i && current == previous)
      ++equal;
    from = to;
    previous = current;
  }
  std::fprintf(stderr, "allowed=%zu visited=%zu migrations=%zu equal=%u backward=0", cpus.size(),
               samples, samples, equal);
  return 0;
}
} // namespace tsc
