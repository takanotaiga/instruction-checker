#define IC_FLAG_VECTOR(op,sel,cc,bits,input)                                  \
  RUN(cpu.arm64.flags.op.sel.cc.u##bits.input, []{                            \
    using namespace arm_flags;                                                \
    return check(op##_##sel##_##cc##_u##bits, Producer::op, Select::sel,       \
                 Cond::cc, bits, Vector::input);                               \
  }),
#define IC_FLAG_WIDTH(op,sel,cc,bits)                                        \
  IC_FLAG_VECTOR(op,sel,cc,bits,zero)                                        \
  IC_FLAG_VECTOR(op,sel,cc,bits,wrap)                                        \
  IC_FLAG_VECTOR(op,sel,cc,bits,carry)                                       \
  IC_FLAG_VECTOR(op,sel,cc,bits,overflow)                                    \
  IC_FLAG_VECTOR(op,sel,cc,bits,high)                                        \
  IC_FLAG_VECTOR(op,sel,cc,bits,borrow)                                      \
  IC_FLAG_VECTOR(op,sel,cc,bits,both_negative)                              \
  IC_FLAG_VECTOR(op,sel,cc,bits,positive)
#define IC_FLAG_BOTH(op,sel,cc) IC_FLAG_WIDTH(op,sel,cc,32) IC_FLAG_WIDTH(op,sel,cc,64)
IC_ALL_SEQUENCES(IC_FLAG_BOTH,adds)
IC_ALL_SEQUENCES(IC_FLAG_BOTH,subs)
IC_ALL_SEQUENCES(IC_FLAG_BOTH,ands)
#undef IC_FLAG_BOTH
#undef IC_FLAG_WIDTH
#undef IC_FLAG_VECTOR
#undef IC_ALL_SEQUENCES
