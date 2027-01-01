#define OP(type, label, op) CHECK(types.label.op, scalar::op<type>),
#define NUMBER(type, label) OP(type,label,arithmetic) OP(type,label,comparison) OP(type,label,conversion)
#define INTEGER(type, label) NUMBER(type,label) OP(type,label,bits) OP(type,label,wide_arithmetic)
INTEGER(int8_t, int8_t)
INTEGER(uint8_t, uint8_t)
INTEGER(int16_t, int16_t)
INTEGER(uint16_t, uint16_t)
INTEGER(int32_t, int32_t)
INTEGER(uint32_t, uint32_t)
INTEGER(int64_t, int64_t)
INTEGER(uint64_t, uint64_t)
INTEGER(char, char)
INTEGER(signed char, signed_char)
INTEGER(unsigned char, unsigned_char)
INTEGER(wchar_t, wchar_t)
INTEGER(char8_t, char8_t)
INTEGER(char16_t, char16_t)
INTEGER(char32_t, char32_t)
INTEGER(short, short)
INTEGER(unsigned short, unsigned_short)
INTEGER(int, int)
INTEGER(unsigned, unsigned)
INTEGER(long, long)
INTEGER(unsigned long, unsigned_long)
INTEGER(long long, long_long)
INTEGER(unsigned long long, unsigned_long_long)
INTEGER(size_t, size_t)
INTEGER(ptrdiff_t, ptrdiff_t)
INTEGER(intptr_t, intptr_t)
INTEGER(uintptr_t, uintptr_t)
NUMBER(float, float)
NUMBER(double, double)
NUMBER(long double, long_double)
OP(float, float, special_values)
OP(double, double, special_values)
OP(long double, long_double, special_values)
CHECK(types.bool.logical, [] {
  volatile bool a=true,b=false;
  return (a||b) && !(a&&b) && !b && a!=b && int(a)==1 && int(b)==0;
}),
#undef INTEGER
#undef NUMBER
#undef OP
