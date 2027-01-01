#pragma once
namespace arm_fp {
enum class Op { frinti, frintx, fcvtzs32, fcvtzs64, fcvtzu32, fcvtzu64, fcvtas32, fcvtas64 };
enum class Mode : uint64_t { nearest, plus, minus, zero };
constexpr uint64_t sign = uint64_t{1} << 63;
constexpr uint64_t fraction_mask = (uint64_t{1} << 52) - 1;
constexpr uint64_t ioc = 1, ixc = 16, exceptions = 0x9f;

struct Input {
  uint64_t bits;
};
constexpr Input value(double x) { return {std::bit_cast<uint64_t>(x)}; }
constexpr Input inputs[] = {value(0.),
                            value(-0.),
                            value(0.5),
                            value(-0.5),
                            value(1.5),
                            value(-1.5),
                            value(2.5),
                            value(-2.5),
                            {1},
                            {sign | 1},
                            {0x7ff0000000000000ULL},
                            {0xfff0000000000000ULL},
                            {0x7ff8000000012345ULL},
                            {0x7ff0000000012345ULL},
                            value(2147483647.),
                            value(2147483647.5),
                            value(0x1p31),
                            value(-0x1p31),
                            value(-2147483649.),
                            value(4294967295.),
                            value(0x1p32),
                            value(0x1.fffffffffffffp62),
                            value(0x1p63),
                            value(-0x1p63),
                            value(-0x1.0000000000001p63),
                            value(0x1.fffffffffffffp63),
                            value(0x1p64),
                            value(0.25),
                            value(-0.75),
                            value(3.0)};

struct State {
  uint64_t control, status;
  static State read() {
    State s;
    asm volatile("mrs %0, fpcr\n\tmrs %1, fpsr" : "=r"(s.control), "=r"(s.status)::"memory");
    return s;
  }
  void apply() const {
    asm volatile("msr fpcr, %0\n\tmsr fpsr, %1\n\tisb" ::"r"(control), "r"(status) : "memory");
  }
  bool operator==(const State &) const = default;
};
struct Save {
  State previous = State::read();
  ~Save() { previous.apply(); }
};
struct Result {
  uint64_t bits, flags;
};
static bool is_float(Op op) { return op == Op::frinti || op == Op::frintx; }

static Result reference(Op op, Mode mode, uint64_t input) {
  bool negative = (input & sign) != 0;
  int exp = int((input >> 52) & 2047) - 1023;
  uint64_t frac = input & fraction_mask;
  bool nan = exp == 1024 && frac != 0;
  if (is_float(op) && exp >= 52) {
    bool signaling = nan && !(frac & (uint64_t{1} << 51));
    return {input, signaling ? ioc : 0};
  }
  if (nan)
    return {0, ioc};
  uint64_t mantissa = frac | (uint64_t{1} << 52);
  uint64_t magnitude = 0;
  bool partial = false, half = false, above = false;
  if (exp >= 64) {
    magnitude = UINT64_MAX;
  } else if (exp >= 52) {
    magnitude = mantissa << (exp - 52);
  } else if (exp >= -1) {
    int shift = 52 - exp;
    uint64_t unit = uint64_t{1} << shift;
    magnitude = mantissa >> shift;
    uint64_t low = mantissa & (unit - 1);
    partial = low != 0;
    half = low == unit / 2;
    above = low > unit / 2;
  } else {
    partial = (input & ~sign) != 0;
  }
  if (is_float(op)) {
    if (partial && ((mode == Mode::plus && !negative) || (mode == Mode::minus && negative) ||
                    (mode == Mode::nearest && (above || (half && (magnitude & 1))))))
      ++magnitude;
    uint64_t bits = input & sign;
    if (magnitude != 0) {
      unsigned top = std::bit_width(magnitude) - 1;
      bits |= (uint64_t(top + 1023) << 52) | ((magnitude << (52 - top)) & fraction_mask);
    }
    return {bits, partial && op == Op::frintx ? ixc : 0};
  }
  if ((op == Op::fcvtas32 || op == Op::fcvtas64) && (half || above))
    ++magnitude;
  bool uns = op == Op::fcvtzu32 || op == Op::fcvtzu64;
  bool small = op == Op::fcvtzs32 || op == Op::fcvtzu32 || op == Op::fcvtas32;
  uint64_t mask = small ? UINT32_MAX : UINT64_MAX;
  uint64_t limit = negative ? (uns ? 0 : (mask >> 1) + 1) : (uns ? mask : mask >> 1);
  bool invalid = exp >= 64 || magnitude > limit;
  if (invalid)
    magnitude = limit;
  uint64_t bits = (negative ? uint64_t(0) - magnitude : magnitude) & mask;
  return {bits, invalid ? ioc : (partial ? ixc : 0)};
}

__attribute__((noinline)) static Result execute(Op op, uint64_t bits) {
  Result r{};
#define ARM_OPERATION(instruction)                                                                 \
  asm volatile("fmov d0, %x[input]\n\t" instruction "\n\tmrs %x[flags], fpsr"                      \
               : [result] "=&r"(r.bits), [flags] "=&r"(r.flags)                                    \
               : [input] "r"(bits)                                                                 \
               : "v0", "memory")
  switch (op) {
  case Op::frinti:
    ARM_OPERATION("frinti d0, d0\n\tfmov %x[result], d0");
    break;
  case Op::frintx:
    ARM_OPERATION("frintx d0, d0\n\tfmov %x[result], d0");
    break;
  case Op::fcvtzs32:
    ARM_OPERATION("fcvtzs %w[result], d0");
    break;
  case Op::fcvtzs64:
    ARM_OPERATION("fcvtzs %x[result], d0");
    break;
  case Op::fcvtzu32:
    ARM_OPERATION("fcvtzu %w[result], d0");
    break;
  case Op::fcvtzu64:
    ARM_OPERATION("fcvtzu %x[result], d0");
    break;
  case Op::fcvtas32:
    ARM_OPERATION("fcvtas %w[result], d0");
    break;
  case Op::fcvtas64:
    ARM_OPERATION("fcvtas %x[result], d0");
    break;
  }
#undef ARM_OPERATION
  return r;
}

static bool verify(Op op, Mode mode, size_t index) {
  const State before = State::read();
  const State configured{static_cast<uint64_t>(mode) << 22, 0};
  uint64_t input = inputs[index].bits;
  Result wanted = reference(op, mode, input), actual{};
  State active;
  {
    Save guard;
    configured.apply();
    active = State::read();
    actual = execute(op, input);
  }
  auto restored = State::read();
  if (restored != before || active != configured) {
    fprintf(stderr, "control/status before=%llx/%llx active=%llx/%llx restored=%llx/%llx",
            (unsigned long long)before.control, (unsigned long long)before.status,
            (unsigned long long)active.control, (unsigned long long)active.status,
            (unsigned long long)restored.control, (unsigned long long)restored.status);
    return false;
  }
  bool nan = is_float(op) && (input & ~sign) > 0x7ff0000000000000ULL;
  bool result_ok = nan ? (actual.bits & 0x7ff8000000000000ULL) == 0x7ff8000000000000ULL
                       : actual.bits == wanted.bits;
  if (!result_ok || (actual.flags & exceptions) != wanted.flags) {
    fprintf(stderr, "input=%016llx expected=%016llx flags=%02llx got=%016llx flags=%02llx",
            (unsigned long long)input, (unsigned long long)wanted.bits,
            (unsigned long long)wanted.flags, (unsigned long long)actual.bits,
            (unsigned long long)actual.flags);
    return false;
  }
  return true;
}
static bool sticky(bool reverse, bool clear) {
  Save guard;
  State{0, 0}.apply();
  auto first = execute(reverse ? Op::fcvtzs64 : Op::frintx, inputs[reverse ? 10 : 4].bits);
  auto second = execute(reverse ? Op::frintx : Op::fcvtzs64, inputs[reverse ? 4 : 10].bits);
  if (clear)
    asm volatile("msr fpsr, xzr\n\tisb" ::: "memory");
  auto final = execute(Op::frinti, inputs[4].bits);
  bool good = (first.flags & exceptions) == (reverse ? ioc : ixc) &&
              (second.flags & exceptions) == (ioc | ixc) &&
              (final.flags & exceptions) == (clear ? 0 : (ioc | ixc));
  if (!good)
    fprintf(stderr, "FPSR first=%llx second=%llx final=%llx", (unsigned long long)first.flags,
            (unsigned long long)second.flags, (unsigned long long) final.flags);
  return good;
}
static bool order(bool reverse) {
  Save guard;
  State{uint64_t{3} << 22, 0x12}.apply();
  for (unsigned i = 0; i < 4; ++i) {
    auto mode = static_cast<Mode>(reverse ? 3 - i : i);
    if (!verify(Op::frintx, mode, 7) || !verify(Op::fcvtzu32, mode, 5) ||
        !verify(Op::frinti, mode, 2))
      return false;
  }
  return true;
}
}
