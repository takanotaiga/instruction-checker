// Reuse the registry's inputs and scalar references. No SIMD/SVE test function
// is called on the host. Only the generated guest executes those opcodes.
#include "vector_arm.cpp"
#include "vector_sve.cpp"
#include "vector_sve2.cpp"
#include "vector_svefp.cpp"
#include "vector_svemem.cpp"
#include "vector_sveextra.cpp"
#include <cstdlib>

static void dump(const char *kind, const char *name, const void *input, size_t size, const void *expected,
                 size_t length, unsigned opcode = 0) {
  std::printf("%s %s %u ", kind, name, opcode);
  for (size_t i = 0; i < size; ++i)
    std::printf("%02x", static_cast<const uint8_t *>(input)[i]);
  std::putchar(' ');
  for (size_t i = 0; i < length; ++i)
    std::printf("%02x", static_cast<const uint8_t *>(expected)[i]);
  std::putchar('\n');
}

static void fixed() {
  using namespace vector_arm;
  auto expand = [](const Snapshot &s) {
    State result{};
    for (int i = 0; i < 8; ++i)
      result.lanes[i] = vectors[s.lanes[i]];
    result.gp = s.gp;
    result.flags = s.flags;
    result.status = s.status;
    return result;
  };
  for (auto &t : cases) {
    auto in = expand(states[t.initial]), out = expand(states[t.expected]);
    constexpr auto bytes = offsetof(State, status) + sizeof(U);
    dump("fixed", t.name, &in, bytes, &out, bytes, t.operation);
  }
}

static void scalable(size_t vl) {
  using namespace vector_sve;
  uint8_t initial[256], out[256];
  std::memset(initial, 0xa5, sizeof(initial));
  for (auto &t : cases) {
    auto width = t.kind == Result::bytes ? 1 : t.kind == Result::dwords ? 8 : 4;
    size_t lanes = t.kind == Result::low || t.kind == Result::scalar ? 1 : vl / width;
    for (size_t i = 0; i < lanes; ++i) {
      auto x = t.expected(vl, i);
      std::memcpy(out + i * width, &x, width);
    }
    dump("sve", t.name, initial, vl, out, lanes * width);
  }
  for (const auto &t : vector_sve2::tests) {
    uint64_t input[32]{t.dest, t.lhs, t.rhs};
    for (size_t i = 0; i < vl; i += 8)
      std::memcpy(out + i, &t.expected, 8);
    dump("sve2", t.name, input, sizeof(input), out, vl);
  }
}

static void floating(size_t vl) {
  using namespace vector_svefp;
  for (size_t i = 0; i < count(); ++i) {
    auto &t = tests[i / 2];
    Bank b{};
    Buffer out{};
    unsigned width = t.unit == 8 ? 8 : 4;
    if (i % 2 == 0) {
      fill(b.z0, t.d, width);
      fill(b.z1, t.n, width);
      fill(b.z2, t.m, width);
      Word value = t.expected == Sum ? std::bit_cast<uint32_t>(float(2 * (vl / 16))) : t.expected;
      fill(out, value, width);
    } else if (t.expected == 3)
      fill(out, 0x80000000, 4);
    dump("fp", name(i), &b, sizeof(b), out.data(), t.limit ? t.limit : vl);
  }
}

static void memory(size_t vl) {
  using namespace vector_svemem;
  for (auto &t : cases) {
    if (t.repeat > vl)
      continue;
    Bank in{};
    for (size_t n = 0; n < in.memory.size(); ++n) {
      in.memory[n] = static_cast<unsigned char>(17 + 59 * n + n / 256);
      in.regs[n] = static_cast<unsigned char>(79 + 37 * n + n / 256);
    }
    for (size_t n = 0; n < std::size(in.offsets); ++n)
      in.offsets[n] = n * (t.bytes == 16 ? 8 : t.bytes);
    Bank out = in;
    expected(out, t, vl);
    dump("memory", t.id, &in, sizeof(in), &out, sizeof(out));
  }
}

static void extra(size_t vl) {
  using namespace vector_sveextra;
  static_assert(offsetof(State, p) == 1024 && offsetof(State, index) == 1056);
  for (auto &t : cases) {
    State in{};
    initialize(t.op, in, vl);
    State out = in;
    reference(t.op, out, vl);
    constexpr size_t size = offsetof(State, index) + sizeof(uint64_t);
    dump("extra", t.name, &in, size, &out, size);
  }
}

int main(int argc, char **argv) {
  if (argc != 2)
    return 2;
  size_t vl = std::strtoul(argv[1], nullptr, 10);
  if (!vl) {
    fixed();
    return 0;
  }
  if (vl > 256 || vl % 16)
    return 2;
  scalable(vl);
  floating(vl);
  memory(vl);
  extra(vl);
}
