// Check each floating type independently, including the C-style suffixed
// spellings. Every MATH row receives a typed operand from a volatile load.
#define ALG_REAL(op, cond, value, ...) ALG_ENTRY("std.cmath." #op "." ALG_TYPE_NAME "." #cond, using T=ALG_TYPE; volatile T source=static_cast<T>(value);T x=source;__VA_ARGS__;)
#define ALG_CHECK(op,cond,value,expected,...) ALG_REAL(op,cond,value,return close(T(std::op(__VA_ARGS__)),T(expected)))
#define ALG_SUFFIX_CHECK(op,cond,value,expected,...) ALG_REAL(op,cond,value,return close(T(std::op(__VA_ARGS__)),T(expected)))
#define ALG_NUMBER(constant, value) ALG_ENTRY("std.numbers." #constant "." ALG_TYPE_NAME ".reference", using T=ALG_TYPE;return close(std::numbers::constant##_v<T>,T(value));)
#if defined(__cpp_lib_math_special_functions)
#define ALG_SPECIAL ALG_CHECK
#define ALG_SPECIAL_SUFFIX ALG_SUFFIX_CHECK
#else
#define ALG_SPECIAL(op,cond,...) {"std.cmath." #op "." ALG_TYPE_NAME "." #cond,nullptr},
#define ALG_SPECIAL_SUFFIX ALG_SPECIAL
#endif
#define ALG_TYPE_NAME "float"
#define ALG_TYPE float
#define MATH(op,...) ALG_CHECK(op,__VA_ARGS__) ALG_SUFFIX_CHECK(op##f,__VA_ARGS__)
#define SPECIAL(op,...) ALG_SPECIAL(op,__VA_ARGS__) ALG_SPECIAL_SUFFIX(op##f,__VA_ARGS__)
#include "floating.inc"
#undef MATH
#undef SPECIAL
#undef ALG_TYPE_NAME
#undef ALG_TYPE
#define ALG_TYPE_NAME "double"
#define ALG_TYPE double
#define MATH ALG_CHECK
#define SPECIAL ALG_SPECIAL
#include "floating.inc"
#undef MATH
#undef SPECIAL
#undef ALG_TYPE_NAME
#undef ALG_TYPE
#define ALG_TYPE_NAME "long_double"
#define ALG_TYPE long double
#define MATH(op,...) ALG_CHECK(op,__VA_ARGS__) ALG_SUFFIX_CHECK(op##l,__VA_ARGS__)
#define SPECIAL(op,...) ALG_SPECIAL(op,__VA_ARGS__) ALG_SPECIAL_SUFFIX(op##l,__VA_ARGS__)
#include "floating.inc"
#undef MATH
#undef SPECIAL
#undef ALG_TYPE_NAME
#undef ALG_TYPE
#undef ALG_REAL
#undef ALG_CHECK
#undef ALG_SUFFIX_CHECK
#undef ALG_NUMBER
#undef ALG_SPECIAL
#undef ALG_SPECIAL_SUFFIX
