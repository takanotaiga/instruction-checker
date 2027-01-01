// Check each floating type independently, including the C-style suffixed
// spellings. Every MATH row receives a typed operand from a volatile load.
#define ALG_REAL(op, cond, value, ...) ALG_ENTRY("std.cmath." #op "." ALG_TYPE_NAME "." #cond, using T=ALG_TYPE; volatile T source=static_cast<T>(value);T x=source;__VA_ARGS__;)
#define ALG_CHECK(op,cond,value,expected,...) ALG_REAL(op,cond,value,return close(T(std::op(__VA_ARGS__)),T(expected)))
#define ALG_SUFFIX_CHECK(op,cond,value,expected,...) ALG_REAL(op,cond,value,return close(T(::op(__VA_ARGS__)),T(expected)))
#define ALG_NUMBER(constant, value) ALG_ENTRY("std.numbers." #constant "." ALG_TYPE_NAME ".reference", using T=ALG_TYPE;return close(std::numbers::constant##_v<T>,T(value));)
// Math special functions may be supplied individually even without the
// aggregate feature-test macro. Make arguments dependent before lookup.
#define ALG_SPECIAL(op,cond,value,expected,...)                                \
  ALG_ENTRY("std.cmath." #op "." ALG_TYPE_NAME "." #cond,                      \
    volatile ALG_TYPE source=static_cast<ALG_TYPE>(value);                      \
    return []<class T>(T x) -> bool {                                          \
      using namespace std;                                                     \
      if constexpr (requires { op(__VA_ARGS__); })                             \
        return close(T(op(__VA_ARGS__)),T(expected));                          \
      else return missing_overload<bool>();                                    \
    }(source);)
#define ALG_SPECIAL_SUFFIX ALG_SPECIAL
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

// The C names with out-parameters or non-floating arguments need individual
// signatures instead of the scalar-value matrix above.
ALG_ENTRY("std.cmath.nan.double.empty", return std::isnan(std::nan(""));)
ALG_ENTRY("std.cmath.nanf.float.empty", return std::isnan(::nanf(""));)
ALG_ENTRY("std.cmath.nanl.long_double.empty", return std::isnan(::nanl(""));)
#define MATH_OUT(type,label,suffix) \
 ALG_ENTRY("std.cmath.frexp" #suffix "." label ".positive", int e=0;return ::frexp##suffix(12,&e)==0.75&&e==4;) \
 ALG_ENTRY("std.cmath.modf" #suffix "." label ".negative", type i=0;return ::modf##suffix(-1.75,&i)==-0.75&&i==-1;) \
 ALG_ENTRY("std.cmath.remquo" #suffix "." label ".nearest", int q=0;return ::remquo##suffix(7,4,&q)==-1&&q==2;) \
 ALG_ENTRY("std.cmath.nextafter" #suffix "." label ".up", return ::nextafter##suffix(1,2)==1+std::numeric_limits<type>::epsilon();) \
 ALG_ENTRY("std.cmath.nexttoward" #suffix "." label ".up", return ::nexttoward##suffix(1,2.L)==1+std::numeric_limits<type>::epsilon();)
MATH_OUT(float,"float",f)
MATH_OUT(long double,"long_double",l)
#undef MATH_OUT
