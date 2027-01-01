// Keep the capability check outside the function issuing the instruction.
// Each registered row owns one operand pair and one expected result.
#define BIT_CASE(prefix, op, bits, label, ...)                                      \
  EXT(cpu.x86.prefix.u##bits.label, x86_bits::available(x86_bits::Op::op),          \
      ([] {                                                                         \
        using U = uint##bits##_t;                                                  \
        using namespace x86_bits;                                                  \
        return check<Op::op,U>(__VA_ARGS__);                                        \
      })),
#define UNARY_MATRIX(prefix, op, bits)                                            \
  BIT_CASE(prefix, op, bits, zero, 0)                                             \
  BIT_CASE(prefix, op, bits, high_bit, high<U>)                                   \
  BIT_CASE(prefix, op, bits, alternating, alternate<U>)                          \
  BIT_CASE(prefix, op, bits, sparse, sparse<U>)                                   \
  BIT_CASE(prefix, op, bits, low_bit, 1)                                         \
  BIT_CASE(prefix, op, bits, ones, ~U(0))
#define SHIFT_MATRIX(op, bits)                                                    \
  BIT_CASE(bmi2.op, op, bits, zero, 0, 3)                                         \
  BIT_CASE(bmi2.op, op, bits, high_bit, high<U>, 1)                               \
  BIT_CASE(bmi2.op, op, bits, alternating, alternate<U>, 5)                       \
  BIT_CASE(bmi2.op, op, bits, positive, sparse<U> ^ high<U>, 7)                   \
  BIT_CASE(bmi2.op, op, bits, count_zero, sparse<U>, 0)                           \
  BIT_CASE(bmi2.op, op, bits, count_width_minus_one, sparse<U>, bits-1)           \
  BIT_CASE(bmi2.op, op, bits, count_width, sparse<U>, bits)                       \
  BIT_CASE(bmi2.op, op, bits, count_width_plus_one, sparse<U>, bits+1)            \
  BIT_CASE(bmi2.op, op, bits, count_max, sparse<U>, ~U(0))
#define MASK_MATRIX(op, bits)                                                     \
  BIT_CASE(bmi2.op, op, bits, zero, 0, sparse<U>)                                 \
  BIT_CASE(bmi2.op, op, bits, mask_zero, ~U(0), 0)                                \
  BIT_CASE(bmi2.op, op, bits, mask_all, sparse<U>, ~U(0))                         \
  BIT_CASE(bmi2.op, op, bits, mask_high_bit, high<U>|1, high<U>)                  \
  BIT_CASE(bmi2.op, op, bits, mask_alternating, sparse<U>, alternate<U>)          \
  BIT_CASE(bmi2.op, op, bits, mask_sparse, alternate<U>, sparse<U>)               \
  BIT_CASE(bmi2.op, op, bits, mask_sparse_full, ~U(0), sparse<U>)
#define BIT_MATRIX(bits)                                                          \
  UNARY_MATRIX(bmi1.tzcnt, tzcnt, bits)                                           \
  UNARY_MATRIX(lzcnt, lzcnt, bits)                                                \
  UNARY_MATRIX(popcnt, popcnt, bits)                                              \
  UNARY_MATRIX(movbe.load, movbe_load, bits)                                      \
  UNARY_MATRIX(movbe.store, movbe_store, bits)                                    \
  SHIFT_MATRIX(shlx,bits)                                                         \
  SHIFT_MATRIX(shrx,bits)                                                         \
  SHIFT_MATRIX(sarx,bits)                                                         \
  MASK_MATRIX(pext,bits)                                                          \
  MASK_MATRIX(pdep,bits)                                                          \
  BIT_CASE(bmi1.bextr,bextr,bits,zero,0,0x0802)                                   \
  BIT_CASE(bmi1.bextr,bextr,bits,high_bit,high<U>,0x0100|(bits-1))                \
  BIT_CASE(bmi1.bextr,bextr,bits,alternating,alternate<U>,0x0b05)                 \
  BIT_CASE(bmi1.bextr,bextr,bits,zero_length,~U(0),7)                             \
  BIT_CASE(bmi1.bextr,bextr,bits,start_at_width,~U(0),0x0800|bits)                \
  BIT_CASE(bmi1.bextr,bextr,bits,truncate,~U(0),0xff00|(bits-2))                  \
  BIT_CASE(bmi1.bextr,bextr,bits,whole_word,sparse<U>,bits<<8)
BIT_MATRIX(32)
BIT_MATRIX(64)
#undef BIT_MATRIX
#undef MASK_MATRIX
#undef SHIFT_MATRIX
#undef UNARY_MATRIX
#undef BIT_CASE
