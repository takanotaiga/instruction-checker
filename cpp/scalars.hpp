#pragma once
#include <cmath>
#include <compare>
#include <concepts>
#include <coroutine>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iterator>
#include <limits>
#include <memory>
#include <new>
#include <span>
#include <stdint.h>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <utility>
#include <vector>

namespace scalar {
namespace detail {

// Runtime loads also keep arithmetic tests distinct from constant evaluation.
template <class T, class U> T read(U input) {
  volatile T operand = static_cast<T>(input);
  return operand;
}

struct Probe {
  const char *condition;
  bool (*test)();
};

#define IC_PROBE(id, ...) {#id, []() -> bool { __VA_ARGS__ }},
#define IC_EXPECT(id, ...) IC_PROBE(id, return (__VA_ARGS__);)
#define IC_V(x) read<T>(x)
#define IC_UPDATE(id, initial, op, rhs, expected)                                                      \
  IC_PROBE(id, T a = IC_V(initial); T &result = (a op IC_V(rhs));                                      \
           return &result == &a && a == (expected);)
#define IC_BOUNDARY std::numeric_limits<T>
#define IC_HI IC_BOUNDARY::max()
#define IC_LO IC_BOUNDARY::lowest()

// Each probe has exactly one primary operator and one input condition.
// Compound and increment expressions check both the value and side effect.
// clang-format off
template <class T> inline constexpr Probe common[] = {
  IC_UPDATE(assign.nonzero, 0, =, 1, 1)
  IC_UPDATE(assign.zero, 1, =, 0, 0)
  IC_EXPECT(equal.same, IC_V(1) == IC_V(1))
  IC_EXPECT(equal.different, !(IC_V(1) == IC_V(0)))
  IC_EXPECT(not_equal.same, !(IC_V(1) != IC_V(1)))
  IC_EXPECT(not_equal.different, IC_V(1) != IC_V(0))
  IC_EXPECT(less.ascending, IC_V(0) < IC_V(1))
  IC_EXPECT(less.equal, !(IC_V(1) < IC_V(1)))
  IC_EXPECT(less.descending, !(IC_V(1) < IC_V(0)))
  IC_EXPECT(greater.ascending, !(IC_V(0) > IC_V(1)))
  IC_EXPECT(greater.equal, !(IC_V(1) > IC_V(1)))
  IC_EXPECT(greater.descending, IC_V(1) > IC_V(0))
  IC_EXPECT(less_equal.ascending, IC_V(0) <= IC_V(1))
  IC_EXPECT(less_equal.equal, IC_V(1) <= IC_V(1))
  IC_EXPECT(less_equal.descending, !(IC_V(1) <= IC_V(0)))
  IC_EXPECT(greater_equal.ascending, !(IC_V(0) >= IC_V(1)))
  IC_EXPECT(greater_equal.equal, IC_V(1) >= IC_V(1))
  IC_EXPECT(greater_equal.descending, IC_V(1) >= IC_V(0))
  IC_EXPECT(spaceship.less, (IC_V(0) <=> IC_V(1)) < 0)
  IC_EXPECT(spaceship.equal, (IC_V(0) <=> IC_V(0)) == 0)
  IC_EXPECT(spaceship.greater, (IC_V(1) <=> IC_V(0)) > 0)
  IC_EXPECT(logical_not.zero, !IC_V(0))
  IC_EXPECT(logical_not.nonzero, !!IC_V(1))
  IC_EXPECT(logical_and.both_true, IC_V(1) && IC_V(1))
  IC_EXPECT(logical_and.false_rhs, !(IC_V(1) && IC_V(0)))
  IC_PROBE(logical_and.short_circuit, bool touched = false; bool result = IC_V(0) && (touched = true); return !touched && !result;)
  IC_EXPECT(logical_or.both_false, !(IC_V(0) || IC_V(0)))
  IC_EXPECT(logical_or.true_rhs, IC_V(0) || IC_V(1))
  IC_PROBE(logical_or.short_circuit, bool touched = false; bool result = IC_V(1) || (touched = true); return !touched && result;)
  IC_PROBE(logical_and.evaluate_rhs, int n=0;bool result=IC_V(1)&&++n;return result && n==1;)
  IC_PROBE(logical_or.evaluate_rhs, int n=0;bool result=IC_V(0)||++n;return result && n==1;)
  IC_PROBE(conditional.skip_false, int n=0;int result=IC_V(1)?7:++n;return result==7 && n==0;)
  IC_PROBE(conditional.skip_true, int n=0;int result=IC_V(0)?++n:7;return result==7 && n==0;)
  IC_PROBE(conditional.true, T a=IC_V(1), b=IC_V(0);return &(IC_V(1) ? a : b)==&a;)
  IC_PROBE(conditional.false, T a=IC_V(1), b=IC_V(0);return &(IC_V(0) ? a : b)==&b;)
  IC_PROBE(comma.sequence, T a=IC_V(0); T &result = (a=IC_V(1),a);return a==1 && &result==&a;)
  IC_EXPECT(functional_cast.one, T(read<int>(1))==1)
  IC_EXPECT(c_style_cast.one, (T)read<int>(1)==1)
  IC_EXPECT(cast_bool.zero, !static_cast<bool>(IC_V(0)))
  IC_EXPECT(cast_bool.nonzero, static_cast<bool>(IC_V(1)))
  IC_EXPECT(unary_plus.promoted, +IC_V(1)==1 && (std::is_same_v<decltype(+IC_V(1)),decltype(T{}+0)>))
  IC_PROBE(sizeof.unevaluated, int called = 0; auto size=sizeof((++called,T{})); return size==sizeof(T) && called==0;)
  IC_PROBE(alignof.address, T x=IC_V(1);return reinterpret_cast<std::uintptr_t>(&x)%alignof(T)==0;)
  IC_EXPECT(typeid.scalar, typeid(T)==typeid(IC_V(1)))
  IC_EXPECT(noexcept.assignment, noexcept(std::declval<T&>()=T{}))
};
// clang-format on

// clang-format off
template <class T> inline constexpr Probe numeric[] = {
  IC_EXPECT(add.normal, IC_V(23)+IC_V(5)==28)
  IC_EXPECT(add.zero, IC_V(23)+IC_V(0)==23)
  IC_EXPECT(sub.normal, IC_V(23)-IC_V(5)==18)
  IC_EXPECT(sub.equal, IC_V(23)-IC_V(23)==0)
  IC_EXPECT(mul.normal, IC_V(23)*IC_V(5)==115)
  IC_EXPECT(mul.zero, IC_V(23)*IC_V(0)==0)
  IC_EXPECT(div.exact, IC_V(25)/IC_V(5)==5)
  IC_EXPECT(div.zero_numerator, IC_V(0)/IC_V(5)==0)
  IC_UPDATE(add_assign.normal,23,+=,5,28)
  IC_UPDATE(sub_assign.normal,23,-=,5,18)
  IC_UPDATE(mul_assign.normal,23,*=,5,115)
  IC_UPDATE(div_assign.normal,25,/=,5,5)
  IC_PROBE(pre_increment.normal, T a=IC_V(23);T &r=++a;return a==24 && &r==&a;)
  IC_PROBE(pre_decrement.normal, T a=IC_V(23);T &r=--a;return a==22 && &r==&a;)
  IC_PROBE(post_increment.normal, T a=IC_V(23);T r=a++;return r==23 && a==24;)
  IC_PROBE(post_decrement.normal, T a=IC_V(23);T r=a--;return r==23 && a==22;)
  IC_EXPECT(cast_int.normal, static_cast<int>(IC_V(23))==23)
  IC_EXPECT(cast_double.normal, static_cast<double>(IC_V(23))==23.0)
  IC_EXPECT(cast_float.normal, static_cast<float>(IC_V(23))==23.0f)
  IC_EXPECT(cast_long_double.normal, static_cast<long double>(IC_V(23))==23.0L)
  IC_EXPECT(less.extremes, IC_V(IC_LO)<IC_V(IC_HI))
  IC_EXPECT(greater.extremes, IC_V(IC_HI)>IC_V(IC_LO))
  IC_EXPECT(spaceship.extremes, (IC_V(IC_LO)<=>IC_V(IC_HI))<0)
};
// clang-format on

// clang-format off
template<class T> inline constexpr Probe signed_values[] = {
  IC_EXPECT(unary_minus.positive, -IC_V(7)==-7)
  IC_EXPECT(unary_minus.negative, -IC_V(-7)==7)
  IC_EXPECT(add.negative, IC_V(-23)+IC_V(5)==-18)
  IC_EXPECT(sub.negative, IC_V(-23)-IC_V(5)==-28)
  IC_EXPECT(mul.negative, IC_V(-23)*IC_V(5)==-115)
  IC_EXPECT(div.negative_dividend, IC_V(-25)/IC_V(5)==-5)
  IC_EXPECT(div.negative_divisor, IC_V(25)/IC_V(-5)==-5)
  IC_EXPECT(div.both_negative, IC_V(-25)/IC_V(-5)==5)
  IC_EXPECT(less.negative, IC_V(-1)<IC_V(0))
  IC_EXPECT(cast_signed.negative, static_cast<long long>(IC_V(-1))==-1)
};
// clang-format on

// Use positive representable values for signed shifts. C++20 specifies
// arithmetic right shift of negative operands. The left operand of every
// shift below is promoted as required by the language.
template <class T> inline constexpr int top = std::numeric_limits<T>::digits - 1;
template <class T> inline constexpr T high = std::numeric_limits<T>::max() / 2 + 1;
// clang-format off
template<class T> inline constexpr Probe integral[] = {
  IC_EXPECT(add.upper_boundary, IC_V(IC_HI-1)+IC_V(1)==IC_HI)
  IC_EXPECT(sub.lower_boundary, IC_V(IC_LO+1)-IC_V(1)==IC_LO)
  IC_EXPECT(mul.high_bits, IC_V(IC_HI/4)*IC_V(3)==IC_HI-IC_HI/4-3)
  IC_EXPECT(div.high_bits, IC_V(IC_HI)/IC_V(2)==IC_HI/2)
  IC_EXPECT(div.truncated, IC_V(23)/IC_V(5)==4)
  IC_EXPECT(mod.normal, IC_V(23)%IC_V(5)==3)
  IC_EXPECT(mod.exact, IC_V(25)%IC_V(5)==0)
  IC_EXPECT(mod.high_bits, IC_V(IC_HI)%IC_V(2)==1)
  IC_UPDATE(mod_assign.normal,23,%=,5,3)
  IC_EXPECT(bit_and.normal, (IC_V(0x53)&IC_V(0x36))==0x12)
  IC_EXPECT(bit_or.normal, (IC_V(0x53)|IC_V(0x36))==0x77)
  IC_EXPECT(bit_xor.normal, (IC_V(0x53)^IC_V(0x36))==0x65)
  IC_EXPECT(bit_not.normal, static_cast<T>(~IC_V(0x53))==static_cast<T>(-84))
  IC_EXPECT(bit_and.high_bits, (IC_V(IC_HI)&IC_V(high<T>))==high<T>)
  IC_EXPECT(bit_or.high_bits, (IC_V(1)|IC_V(high<T>))==high<T>+1)
  IC_EXPECT(bit_xor.high_bits, (IC_V(IC_HI)^IC_V(high<T>))==high<T>-1)
  IC_EXPECT(bit_not.zero, static_cast<T>(~IC_V(0))==static_cast<T>(-1))
  IC_UPDATE(and_assign.normal,0x53,&=,0x36,0x12)
  IC_UPDATE(or_assign.normal,0x53,|=,0x36,0x77)
  IC_UPDATE(xor_assign.normal,0x53,^=,0x36,0x65)
  IC_EXPECT(shift_left.zero, (IC_V(5)<<IC_V(0))==5)
  IC_EXPECT(shift_right.zero, (IC_V(5)>>IC_V(0))==5)
  IC_EXPECT(shift_left.normal, (IC_V(5)<<IC_V(2))==20)
  IC_EXPECT(shift_right.normal, (IC_V(23)>>IC_V(2))==5)
  IC_EXPECT(shift_left.high_bit, (IC_V(1)<<IC_V(top<T>))==high<T>)
  IC_EXPECT(shift_right.high_bit, (IC_V(high<T>)>>IC_V(top<T>))==1)
  IC_UPDATE(shift_left_assign.normal,5,<<=,2,20)
  IC_UPDATE(shift_right_assign.normal,23,>>=,2,5)
  IC_UPDATE(shift_left_assign.high_bit,1,<<=,top<T>,high<T>)
  IC_UPDATE(shift_right_assign.high_bit,high<T>,>>=,top<T>,1)
  IC_EXPECT(cast_narrow.low_byte, static_cast<std::uint8_t>(IC_V(IC_HI))==std::uint8_t(IC_HI))
  IC_EXPECT(cast_widen.maximum, static_cast<std::uintmax_t>(IC_V(IC_HI))==std::uintmax_t(IC_HI))
};
// clang-format on

// clang-format off
template<class T> inline constexpr Probe signed_integral[] = {
  IC_EXPECT(div.truncate_toward_zero, IC_V(-23)/IC_V(5)==-4)
  IC_EXPECT(div.lower_boundary, IC_V(IC_LO)/IC_V(2)==IC_LO/2)
  IC_EXPECT(mod.negative_dividend, IC_V(-23)%IC_V(5)==-3)
  IC_EXPECT(mod.negative_divisor, IC_V(23)%IC_V(-5)==3)
  IC_EXPECT(mod.both_negative, IC_V(-23)%IC_V(-5)==-3)
  IC_UPDATE(mod_assign.negative,-23,%=,5,-3)
  IC_EXPECT(shift_left.sign_bit, static_cast<T>(IC_V(1)<<IC_V(top<T>+1))==IC_LO)
  IC_EXPECT(shift_right.negative, (IC_V(-7)>>IC_V(1))==-4)
  IC_EXPECT(shift_right.sign_extend, (IC_V(IC_LO)>>IC_V(top<T>+1))==-1)
  IC_UPDATE(shift_right_assign.negative,-7,>>=,1,-4)
  IC_EXPECT(cast_unsigned.negative, static_cast<std::make_unsigned_t<T>>(IC_V(-1))==std::numeric_limits<std::make_unsigned_t<T>>::max())
  IC_EXPECT(cast_signed.minimum, static_cast<std::intmax_t>(IC_V(IC_LO))==std::intmax_t(IC_LO))
};
// clang-format on

// For narrow types the modulo reduction occurs when storing the promoted
// expression. Multiplying by two remains representable in int for those types.
// clang-format off
template<class T> inline constexpr Probe unsigned_integral[] = {
  IC_EXPECT(unary_minus.wrap, static_cast<T>(-IC_V(1))==IC_HI)
  IC_EXPECT(add.wrap, static_cast<T>(IC_V(IC_HI)+IC_V(1))==0)
  IC_EXPECT(sub.wrap, static_cast<T>(IC_V(0)-IC_V(1))==IC_HI)
  IC_EXPECT(mul.wrap, static_cast<T>(IC_V(IC_HI)*IC_V(2))==IC_HI-1)
  IC_UPDATE(add_assign.wrap,IC_HI,+=,1,0)
  IC_UPDATE(sub_assign.wrap,0,-=,1,IC_HI)
  IC_UPDATE(mul_assign.wrap,IC_HI,*=,2,IC_HI-1)
  IC_PROBE(post_increment.wrap,T x=IC_V(IC_HI);T old=x++;return old==IC_HI && x==0;)
  IC_PROBE(post_decrement.wrap,T x=IC_V(0);T old=x--;return old==0 && x==IC_HI;)
  IC_PROBE(pre_increment.wrap,T x=IC_V(IC_HI);return ++x==0;)
  IC_PROBE(pre_decrement.wrap,T x=IC_V(0);return --x==IC_HI;)
  IC_EXPECT(shift_left.discard_high, static_cast<T>(IC_V(high<T>)<<IC_V(1))==0)
  IC_EXPECT(cast_signed.high_bit, static_cast<std::make_signed_t<T>>(IC_V(IC_HI))==-1)
};
// clang-format on

// clang-format off
template<class T> inline constexpr Probe floating[] = {
  IC_EXPECT(add.fraction, IC_V(0.5)+IC_V(0.25)==T(0.75))
  IC_EXPECT(sub.fraction, IC_V(1.25)-IC_V(0.5)==T(0.75))
  IC_EXPECT(mul.fraction, IC_V(1.5)*IC_V(-0.5)==T(-0.75))
  IC_EXPECT(div.fraction, IC_V(7)/IC_V(2)==T(3.5))
  IC_EXPECT(div.rounding, IC_V(23)/IC_V(5)==T(4.6L))
  IC_EXPECT(add.epsilon, IC_V(1)+IC_V(IC_BOUNDARY::epsilon())==std::nextafter(T(1),T(2)))
  IC_EXPECT(add.cancel, IC_V(IC_HI)+IC_V(IC_LO)==0)
  IC_EXPECT(add.subnormal, IC_V(IC_BOUNDARY::denorm_min())+IC_V(IC_BOUNDARY::denorm_min())==T(2)*IC_BOUNDARY::denorm_min())
  IC_EXPECT(unary_minus.negative_zero, !std::signbit(-IC_V(-0.0)))
  IC_EXPECT(unary_plus.negative_zero, std::signbit(+IC_V(-0.0)))
  IC_EXPECT(mul.negative_zero,std::signbit(IC_V(-1)*IC_V(0)))
  IC_EXPECT(equal.signed_zero, IC_V(-0.0)==IC_V(0.0))
  IC_EXPECT(spaceship.signed_zero, (IC_V(-0.0)<=>IC_V(0.0))==0)
  IC_EXPECT(mul.infinity, std::isinf(IC_V(IC_BOUNDARY::infinity())*IC_V(2)))
  IC_EXPECT(greater.infinity, IC_V(IC_BOUNDARY::infinity())>IC_V(IC_HI))
  IC_EXPECT(less.negative_infinity, IC_V(-IC_BOUNDARY::infinity())<IC_V(IC_LO))
  IC_EXPECT(add.nan, std::isnan(IC_V(IC_BOUNDARY::quiet_NaN())+IC_V(1)))
  IC_EXPECT(equal.nan, !(IC_V(IC_BOUNDARY::quiet_NaN())==IC_V(IC_BOUNDARY::quiet_NaN())))
  IC_EXPECT(not_equal.nan, IC_V(IC_BOUNDARY::quiet_NaN())!=IC_V(IC_BOUNDARY::quiet_NaN()))
  IC_EXPECT(less.nan, !(IC_V(IC_BOUNDARY::quiet_NaN())<IC_V(1)))
  IC_EXPECT(greater.nan, !(IC_V(IC_BOUNDARY::quiet_NaN())>IC_V(1)))
  IC_EXPECT(less_equal.nan, !(IC_V(IC_BOUNDARY::quiet_NaN())<=IC_V(1)))
  IC_EXPECT(greater_equal.nan, !(IC_V(IC_BOUNDARY::quiet_NaN())>=IC_V(1)))
  IC_EXPECT(spaceship.nan, (IC_V(IC_BOUNDARY::quiet_NaN())<=>IC_V(1))==std::partial_ordering::unordered)
  IC_EXPECT(cast_int.truncate_negative, static_cast<int>(IC_V(-3.75))==-3)
  IC_EXPECT(cast_uint.truncate_positive, static_cast<unsigned>(IC_V(3.75))==3)
  IC_EXPECT(cast_bool.negative_zero, !static_cast<bool>(IC_V(-0.0)))
};
// clang-format on

// These expressions intentionally operate on bool after integral promotion.
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wbool-operation"
#pragma clang diagnostic ignored "-Wbitwise-instead-of-logical"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wbool-operation"
#pragma GCC diagnostic ignored "-Wint-in-bool-context"
#endif

// clang-format off
inline constexpr Probe boolean[] = {
  IC_EXPECT(bit_not.promote, ~read<bool>(false)==-1)
#define IC_BOOL_UPDATE(id, op, rhs, expected) IC_PROBE(id, bool a=read<bool>(true); bool &r=(a op read<bool>(rhs)); return a==expected && &r==&a;)
  IC_BOOL_UPDATE(add_assign.promote,+=,true,true)
  IC_BOOL_UPDATE(sub_assign.promote,-=,true,false)
  IC_BOOL_UPDATE(mul_assign.promote,*=,false,false)
  IC_BOOL_UPDATE(div_assign.promote,/=,true,true)
  IC_BOOL_UPDATE(mod_assign.promote,%=,true,false)
  IC_BOOL_UPDATE(and_assign.promote,&=,false,false)
  IC_BOOL_UPDATE(or_assign.promote,|=,false,true)
  IC_BOOL_UPDATE(xor_assign.promote,^=,true,false)
  IC_BOOL_UPDATE(shift_left_assign.promote,<<=,true,true)
  IC_BOOL_UPDATE(shift_right_assign.promote,>>=,true,false)
#undef IC_BOOL_UPDATE
  IC_EXPECT(unary_minus.promote, -read<bool>(true)==-1)
  IC_EXPECT(add.promote, read<bool>(true)+read<bool>(true)==2)
  IC_EXPECT(sub.promote, read<bool>(false)-read<bool>(true)==-1)
  IC_EXPECT(mul.promote, read<bool>(true)*read<bool>(true)==1)
  IC_EXPECT(div.promote, read<bool>(true)/read<bool>(true)==1)
  IC_EXPECT(mod.promote, read<bool>(true)%read<bool>(true)==0)
  IC_EXPECT(bit_and.promote, (read<bool>(true)&read<bool>(false))==0)
  IC_EXPECT(bit_or.promote, (read<bool>(true)|read<bool>(false))==1)
  IC_EXPECT(bit_xor.promote, (read<bool>(true)^read<bool>(true))==0)
  IC_EXPECT(shift_left.promote, (read<bool>(true)<<read<bool>(true))==2)
  IC_EXPECT(shift_right.promote, (read<bool>(true)>>read<bool>(true))==0)
};
// clang-format on

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

// clang-format off
template<class T> inline constexpr Probe pointers[] = {
  IC_PROBE(address_of.object, T a=IC_V(1);return &a==std::addressof(a);)
  IC_PROBE(dereference.write, T a=IC_V(0);T *p=read<T*>(&a);*p=IC_V(1);return a==1;)
  IC_PROBE(subscript.middle, T a[]{T(0),T(1),T(0)};return a[read<int>(1)]==1;)
  IC_PROBE(subscript.reversed, T a[]{T(0),T(1)};return read<int>(1)[a]==1;)
  IC_PROBE(add.one_past, T a[3]{};return a+read<int>(3)==std::end(a);)
  IC_PROBE(add.reversed, T a[3]{};return read<int>(2)+a==&a[2];)
  IC_PROBE(sub.offset, T a[3]{};return std::end(a)-read<int>(3)==a;)
  IC_PROBE(sub.difference, T a[3]{};return read<T*>(a)-std::end(a)==-3;)
  IC_PROBE(add_assign.forward, T a[3]{};T *p=a;p+=read<int>(2);return p==&a[2];)
  IC_PROBE(sub_assign.backward, T a[3]{};T *p=std::end(a);p-=read<int>(2);return p==&a[1];)
  IC_PROBE(pre_increment.forward, T a[2]{};T *p=read<T*>(a);return ++p==&a[1];)
  IC_PROBE(pre_decrement.backward, T a[2]{};T *p=read<T*>(a+1);return --p==a;)
  IC_PROBE(post_increment.forward, T a[2]{};T *p=read<T*>(a);T *old=p++;return old==a&&p==&a[1];)
  IC_PROBE(post_decrement.backward, T a[2]{};T *p=read<T*>(a+1);T *old=p--;return old==&a[1]&&p==a;)
  IC_PROBE(assign.null,T a{};T *p=&a;T *&r=(p=read<T*>(nullptr));return !p && &r==&p;)
  IC_PROBE(unary_plus.identity,T a{};return +read<T*>(&a)==&a;)
  IC_PROBE(conditional.select,T a[2]{};return (read<bool>(true)?&a[0]:&a[1])==a;)
  IC_PROBE(logical_and.nonnull,T a{};return read<T*>(&a) && read<T*>(&a);)
  IC_PROBE(logical_or.null,T a{};return read<T*>(nullptr) || read<T*>(&a);)
  IC_PROBE(equal.null, return read<T*>(nullptr)==nullptr;)
  IC_PROBE(not_equal.nonnull, T a{};return read<T*>(&a)!=nullptr;)
  IC_PROBE(less.same_array, T a[2]{};return read<T*>(a)<&a[1];)
  IC_PROBE(greater.same_array,T a[2]{};return read<T*>(a+1)>a;)
  IC_PROBE(less_equal.same_array,T a[2]{};return read<T*>(a)<=&a[1];)
  IC_PROBE(greater_equal.same_array,T a[2]{};return read<T*>(a+1)>=a;)
  IC_PROBE(spaceship.same_array,T a[2]{};return (read<T*>(a)<=>&a[1])<0;)
  IC_PROBE(logical_not.null,return !read<T*>(nullptr);)
  IC_PROBE(cast_void.roundtrip,T a{};void* p=read<T*>(&a);return static_cast<T*>(p)==&a;)
  IC_PROBE(const_cast.write,T a{};const T* p=read<T*>(&a);*const_cast<T*>(p)=IC_V(1);return a==1;)
  IC_PROBE(reinterpret_cast.roundtrip,T a{};auto addr=reinterpret_cast<std::uintptr_t>(read<T*>(&a));return reinterpret_cast<T*>(addr)==&a;)
  IC_PROBE(new.object, T *p=new T(IC_V(1));bool ok=*p==1;delete p;return ok;)
  IC_PROBE(new_array.value_init,T *p=new T[read<int>(2)]{};bool ok=p[1]==0;delete[] p;return ok;)
  IC_PROBE(delete.null,T *p=read<T*>(nullptr);delete p;return true;)
  IC_PROBE(delete_array.null,T *p=read<T*>(nullptr);delete[] p;return true;)
};
// clang-format on

// Comparing unlike signs directly is the behavior under test.
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-compare"
#endif
// Standard arithmetic conversions. The caller supplies the expected common
// type as an independent oracle, including promotions of 8/16-bit integers.
// clang-format off
#define IC_MIXED_UPDATE(id, initial, op, rhs, expected) \
  IC_PROBE(id, L value=read<L>(initial);L &ref=(value op read<R>(rhs));return &ref==&value && value==L(expected);)
template<class L, class R, class C> inline constexpr Probe mixed[] = {
  IC_MIXED_UPDATE(assign.normal,0,=,5,5)
  IC_MIXED_UPDATE(add_assign.normal,23,+=,5,28)
  IC_MIXED_UPDATE(sub_assign.normal,23,-=,5,18)
  IC_MIXED_UPDATE(mul_assign.normal,23,*=,5,115)
  IC_MIXED_UPDATE(div_assign.exact,25,/=,5,5)
#define IC_MIX(id, op, x, y, result) IC_EXPECT(id, (std::is_same_v<decltype(L{} op R{}), C>) && (read<L>(x) op read<R>(y))==C(result))
  IC_MIX(add.normal,+,23,5,28)
  IC_MIX(sub.normal,-,23,5,18)
  IC_MIX(mul.normal,*,23,5,115)
  IC_MIX(div.exact,/,25,5,5)
  IC_EXPECT(conditional.common_type, (std::is_same_v<decltype(true ? L{} : R{}),C>) && (read<bool>(false) ? read<L>(0) : read<R>(1))==C(1))
  IC_EXPECT(equal.normal, read<L>(5)==read<R>(5))
  IC_EXPECT(not_equal.normal, read<L>(3)!=read<R>(5))
  IC_EXPECT(less.normal, read<L>(3)<read<R>(5))
  IC_EXPECT(less_equal.normal, read<L>(3)<=read<R>(5))
  IC_EXPECT(greater.normal, read<L>(5)>read<R>(3))
  IC_EXPECT(greater_equal.normal, read<L>(5)>=read<R>(3))
#undef IC_MIX
};
// clang-format on

// clang-format off
template<class L, class R, class C> inline constexpr Probe mixed_integral[] = {
  IC_MIXED_UPDATE(mod_assign.normal,23,%=,5,3)
  IC_MIXED_UPDATE(and_assign.normal,0x53,&=,0x36,0x12)
  IC_MIXED_UPDATE(or_assign.normal,0x53,|=,0x36,0x77)
  IC_MIXED_UPDATE(xor_assign.normal,0x53,^=,0x36,0x65)
  IC_MIXED_UPDATE(shift_left_assign.normal,5,<<=,2,20)
  IC_MIXED_UPDATE(shift_right_assign.normal,23,>>=,2,5)
  IC_EXPECT(shift_left.normal,(read<L>(5)<<read<R>(2))==20)
  IC_EXPECT(shift_right.normal,(read<L>(23)>>read<R>(2))==5)
#undef IC_MIXED_UPDATE
  IC_EXPECT(mod.normal, (read<L>(23)%read<R>(5))==C(3))
  IC_EXPECT(bit_and.normal, (read<L>(0x53)&read<R>(0x36))==C(0x12))
  IC_EXPECT(bit_or.normal, (read<L>(0x53)|read<R>(0x36))==C(0x77))
  IC_EXPECT(bit_xor.normal, (read<L>(0x53)^read<R>(0x36))==C(0x65))
};
// clang-format on

// clang-format off
template<class S,class U,class C> inline constexpr Probe mixed_sign[] = {
  IC_EXPECT(less.negative_vs_unsigned, (read<S>(-1)<read<U>(1))==std::is_signed_v<C>)
  IC_EXPECT(greater.negative_vs_unsigned, (read<S>(-1)>read<U>(1))==std::is_unsigned_v<C>)
  IC_EXPECT(equal.negative_vs_max,(read<S>(-1)==read<U>(std::numeric_limits<U>::max()))==(std::is_unsigned_v<C> && sizeof(C)==sizeof(U)))
  IC_EXPECT(add.negative_vs_unsigned, read<S>(-1)+read<U>(2)==C(1))
  IC_EXPECT(sub.negative_vs_unsigned, read<S>(-1)-read<U>(2)==C(-3))
  IC_EXPECT(mul.negative_vs_unsigned, read<S>(-1)*read<U>(2)==C(-2))
  IC_EXPECT(div.negative_vs_unsigned, read<S>(-1)/read<U>(2)==(std::is_unsigned_v<C>?std::numeric_limits<C>::max()/2:0))
  IC_EXPECT(mod.negative_vs_unsigned, read<S>(-1)%read<U>(2)==C(std::is_unsigned_v<C>?1:-1))
};
// clang-format on
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

// A conversion row is emitted for every source spelling and every fundamental
// arithmetic target. Seven is exactly representable by every non-bool target.
template <class From, class To> bool cast_positive() {
  constexpr int expected = std::is_same_v<From, bool> || std::is_same_v<To, bool> ? 1 : 7;
  return static_cast<To>(read<From>(7)) == expected;
}

// clang-format off
template<class T> inline constexpr Probe conversions[] = {
#define IC_CONVERT(target, label) {"static_cast." #label ".positive", cast_positive<T,target>},
  IC_CONVERT(bool,bool)
  IC_CONVERT(char,char)
  IC_CONVERT(signed char,signed_char)
  IC_CONVERT(unsigned char,unsigned_char)
  IC_CONVERT(wchar_t,wchar_t)
  IC_CONVERT(char8_t,char8_t)
  IC_CONVERT(char16_t,char16_t)
  IC_CONVERT(char32_t,char32_t)
  IC_CONVERT(short,short)
  IC_CONVERT(unsigned short,unsigned_short)
  IC_CONVERT(int,int)
  IC_CONVERT(unsigned,unsigned)
  IC_CONVERT(long,long)
  IC_CONVERT(unsigned long,unsigned_long)
  IC_CONVERT(long long,long_long)
  IC_CONVERT(unsigned long long,unsigned_long_long)
  IC_CONVERT(float,float)
  IC_CONVERT(double,double)
  IC_CONVERT(long double,long_double)
#undef IC_CONVERT
};
// clang-format on

struct Member {
  int value;
  int plus(int n) const { return value + n; }
};
struct Child : Member {};
enum class Code : unsigned { low = 1, high = 3 };
enum Rank { first = 1, second = 2 };
inline int increment(int n) noexcept { return n + 1; }
template <class... T> int fold_left(T... n) { return (... - n); }
template <class... T> int fold_right(T... n) { return (n - ...); }
template <class T> constexpr bool supports_add = requires(T x) { x + x; };
template <class T> constexpr bool has_value_type = requires { typename T::value_type; };

struct Base {
  virtual ~Base() = default;
};
struct Derived : Base {};
struct Lifetime {
  int *count;
  ~Lifetime() { ++*count; }
};
struct AwaitableTask {
  struct promise_type {
    AwaitableTask get_return_object() { return {}; }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    std::suspend_never yield_value(int &i) noexcept {
      ++i;
      return {};
    }
    void return_void() {}
    void unhandled_exception() { std::terminate(); }
  };
};
inline AwaitableTask yield_once(int &i) { co_yield i; }
inline AwaitableTask await_once(int &i) {
  co_await std::suspend_never{};
  ++i;
}
template <class... Args> std::size_t pack_size(Args... args) { return sizeof...(args); }

// clang-format off
inline constexpr Probe other[] = {
  IC_PROBE(conversion.lvalue_to_rvalue,int x=read<int>(7);int &r=x;int y=r;x=8;return y==7;)
  IC_PROBE(conversion.array_to_pointer,int x[2]={7,8};int *p=x;return p==&x[0] && p[1]==8;)
  IC_PROBE(conversion.function_to_pointer,int (*p)(int) noexcept=increment;return p(read<int>(7))==8;)
  IC_PROBE(conversion.temporary_materialization,const Member& r=Member{read<int>(7)};return r.value==7;)
  IC_PROBE(conversion.qualification,int n=7;const int* ptr=read<int*>(&n);return ptr==&n;)
  IC_PROBE(conversion.integral_promotion,int x=read<unsigned char>(255);return x==255;)
  IC_PROBE(conversion.floating_promotion,double x=read<float>(0.5f);return x==0.5;)
  IC_PROBE(conversion.integral,unsigned char n=read<int>(257);return n==1;)
  IC_PROBE(conversion.floating,float x=read<double>(0.5);return x==0.5f;)
  IC_PROBE(conversion.floating_integral,int x=read<float>(-2.5f);return x==-2;)
  IC_PROBE(conversion.derived_pointer,Child x{};Member *p=read<Child*>(&x);return p==&x;)
  IC_PROBE(conversion.member_pointer,Child x{{7}};int Child::*p=&Member::value;return x.*p==7;)
  IC_PROBE(conversion.function_noexcept,int (*p)(int)=increment;return p(read<int>(2))==3;)
  IC_PROBE(conversion.boolean,int n=0;bool present=read<int*>(&n);return present;)
  IC_PROBE(member_pointer.equal_null,int Member::*p=nullptr;return p==nullptr;)
  IC_PROBE(member_pointer.not_equal_null,int Member::*p=&Member::value;return p!=nullptr;)
  IC_PROBE(member_pointer.bool_conversion,int Member::*p=&Member::value;return bool(p);)
  IC_PROBE(member_pointer.write,Member x{};int Member::*p=&Member::value;x.*p=read<int>(7);return x.value==7;)
  IC_PROBE(member_function_pointer.equal_null,int (Member::*p)(int)const=nullptr;return p==nullptr;)
  IC_PROBE(member_function_pointer.conversion,Child x{{7}};int (Child::*p)(int)const=&Member::plus;return (x.*p)(3)==10;)
  IC_EXPECT(nullptr.equal,nullptr==read<int*>(nullptr))
  IC_EXPECT(enum_class.spaceship,(read<Code>(Code::low)<=>read<Code>(Code::high))<0)
  IC_EXPECT(enum_class.static_cast,static_cast<unsigned>(read<Code>(Code::high))==3)
  IC_EXPECT(enum.promotion,+read<Rank>(first)==1)
  IC_EXPECT(enum.add,read<Rank>(first)+read<Rank>(second)==3)
  IC_EXPECT(enum.bit_or,(read<Rank>(first)|read<Rank>(second))==3)
  IC_EXPECT(fold.left,fold_left(read<int>(10),3,2)==5)
  IC_EXPECT(fold.right,fold_right(read<int>(10),3,2)==9)
  IC_EXPECT(requires.simple,supports_add<int>)
  IC_EXPECT(requires.invalid,!supports_add<Member>)
  IC_EXPECT(requires.type,has_value_type<std::vector<int>>)
  IC_EXPECT(requires.compound,requires(int n){ { n+1 } noexcept -> std::same_as<int>; })
  IC_EXPECT(requires.nested,requires { requires sizeof(char)==1; })
  IC_EXPECT(noexcept.may_throw,!noexcept(read<int>(1)))
  IC_PROBE(destruction.explicit,int n=0;alignas(Lifetime) std::byte raw[sizeof(Lifetime)];auto p=::new(raw) Lifetime{&n};p->~Lifetime();return n==1;)
  IC_PROBE(lambda.capture,int x=read<int>(7);auto f=[x]{return x;};++x;return f()==7;)
  IC_PROBE(dot.field,Member x{read<int>(7)};return x.value==7;)
  IC_PROBE(arrow.field,Member x{7};Member *p=read<Member*>(&x);return p->value==7;)
  IC_PROBE(dot_star.field,Member x{read<int>(7)};auto m=&Member::value;return x.*m==7;)
  IC_PROBE(arrow_star.field,Member x{7};auto m=&Member::value;return read<Member*>(&x)->*m==7;)
  IC_PROBE(dot_star.member_function,Member x{read<int>(7)};auto m=&Member::plus;return (x.*m)(2)==9;)
  IC_PROBE(arrow_star.member_function,Member x{7};auto m=&Member::plus;return (read<Member*>(&x)->*m)(2)==9;)
  IC_PROBE(call.function_pointer,auto f=+[](int n){return n*2;};return read<decltype(f)>(f)(3)==6;)
  IC_PROBE(call.lambda,auto f=[](int n){return n*3;};return f(read<int>(3))==9;)
  IC_PROBE(delete.destructor,int n=0;auto *p=new Lifetime{&n};delete p;return n==1;)
  IC_PROBE(delete_array.destructor,int n=0;auto *p=new Lifetime[2]{{&n},{&n}};delete[] p;return n==2;)
  IC_PROBE(new.placement,alignas(int) std::byte buf[sizeof(int)];auto* p=::new(buf) int(read<int>(7));return *p==7;)
  IC_PROBE(new.nothrow,int *p=new(std::nothrow) int(read<int>(7));bool ok=p&&*p==7;delete p;return ok;)
  IC_PROBE(new_array.empty,auto *p=new int[read<int>(0)];bool ok=p!=nullptr;delete[] p;return ok;)
  IC_PROBE(dynamic_cast.downcast,Derived d;Base *p=read<Base*>(&d);return dynamic_cast<Derived*>(p)==&d;)
  IC_PROBE(dynamic_cast.mismatch,Base b;Base *p=read<Base*>(&b);return dynamic_cast<Derived*>(p)==nullptr;)
  IC_PROBE(dynamic_cast.reference,Base b;try{(void)dynamic_cast<Derived&>(*read<Base*>(&b));}catch(const std::bad_cast&){return true;}return false;)
  IC_PROBE(typeid.polymorphic,Derived d;Base *p=read<Base*>(&d);return typeid(*p)==typeid(Derived);)
  IC_PROBE(typeid.null_polymorphic,Base *p=read<Base*>(nullptr);try{(void)typeid(*p);}catch(const std::bad_typeid&){return true;}return false;)
  IC_EXPECT(sizeof_pack.empty,pack_size()==0)
  IC_EXPECT(sizeof_pack.mixed,pack_size(1,2.0,"x")==3)
  IC_PROBE(throw.value,try{throw read<int>(7);}catch(int x){return x==7;})
  IC_PROBE(throw.rethrow,try{try{throw read<int>(7);}catch(...){throw;}}catch(int x){return x==7;})
  IC_PROBE(co_await.ready,int i=read<int>(0);await_once(i);return i==1;)
  IC_PROBE(co_yield.value,int i=read<int>(0);yield_once(i);return i==1;)
};
// clang-format on

struct Group {
  const char *prefix;
  std::span<const Probe> entries;
};

template <class T> constexpr std::span<const Probe> sign_group() {
  if constexpr (std::is_signed_v<T>)
    return signed_integral<T>;
  else
    return unsigned_integral<T>;
}

template <class T> constexpr std::span<const Probe> negatives() {
  if constexpr (std::is_signed_v<T>)
    return signed_values<T>;
  else
    return {};
}

#define IC_BASE(T, label)                                                                              \
  {"types." #label ".", common<T>}, {"types." #label ".", conversions<T>},                             \
      {"types." #label ".pointer.", pointers<T>},
#define IC_NUMBER(T, label)                                                                            \
  IC_BASE(T, label){"types." #label ".", numeric<T>}, {"types." #label ".", negatives<T>()},
#define IC_INT(T, label)                                                                               \
  IC_NUMBER(T, label){"types." #label ".", integral<T>}, {"types." #label ".", sign_group<T>()},
#define IC_FLOAT(T, label) IC_NUMBER(T, label){"types." #label ".", floating<T>},
#define IC_PAIR(L, R, C)                                                                               \
  {"types." #L "." #R ".", mixed<L, R, C>}, {"types." #R "." #L ".", mixed<R, L, C>},
#define IC_INT_PAIR(L, R, C)                                                                           \
  IC_PAIR(L, R, C){"types." #L "." #R ".", mixed_sign<L, R, C>},                                       \
      {"types." #L "." #R ".", mixed_integral<L, R, C>},                                               \
      {"types." #R "." #L ".", mixed_integral<R, L, C>},
// clang-format off
inline constexpr Group groups[] = {
  IC_BASE(bool,bool)
  {"types.bool.",boolean},
  IC_INT(std::int8_t,int8_t)
  IC_INT(std::uint8_t,uint8_t)
  IC_INT(std::int16_t,int16_t)
  IC_INT(std::uint16_t,uint16_t)
  IC_INT(std::int32_t,int32_t)
  IC_INT(std::uint32_t,uint32_t)
  IC_INT(std::int64_t,int64_t)
  IC_INT(std::uint64_t,uint64_t)
  IC_INT(std::int_least8_t,int_least8_t)
  IC_INT(std::uint_least8_t,uint_least8_t)
  IC_INT(std::int_least16_t,int_least16_t)
  IC_INT(std::uint_least16_t,uint_least16_t)
  IC_INT(std::int_least32_t,int_least32_t)
  IC_INT(std::uint_least32_t,uint_least32_t)
  IC_INT(std::int_least64_t,int_least64_t)
  IC_INT(std::uint_least64_t,uint_least64_t)
  IC_INT(std::int_fast8_t,int_fast8_t)
  IC_INT(std::uint_fast8_t,uint_fast8_t)
  IC_INT(std::int_fast16_t,int_fast16_t)
  IC_INT(std::uint_fast16_t,uint_fast16_t)
  IC_INT(std::int_fast32_t,int_fast32_t)
  IC_INT(std::uint_fast32_t,uint_fast32_t)
  IC_INT(std::int_fast64_t,int_fast64_t)
  IC_INT(std::uint_fast64_t,uint_fast64_t)
  IC_INT(std::intmax_t,intmax_t)
  IC_INT(std::uintmax_t,uintmax_t)
  IC_INT(char,char)
  IC_INT(signed char,signed_char)
  IC_INT(unsigned char,unsigned_char)
  IC_INT(wchar_t,wchar_t)
  IC_INT(char8_t,char8_t)
  IC_INT(char16_t,char16_t)
  IC_INT(char32_t,char32_t)
  IC_INT(short,short)
  IC_INT(unsigned short,unsigned_short)
  IC_INT(int,int)
  IC_INT(unsigned,unsigned)
  IC_INT(long,long)
  IC_INT(unsigned long,unsigned_long)
  IC_INT(long long,long_long)
  IC_INT(unsigned long long,unsigned_long_long)
  IC_INT(std::size_t,size_t)
  IC_INT(std::ptrdiff_t,ptrdiff_t)
  IC_INT(std::intptr_t,intptr_t)
  IC_INT(std::uintptr_t,uintptr_t)
  IC_FLOAT(float,float)
  IC_FLOAT(double,double)
  IC_FLOAT(long double,long_double)
  IC_INT_PAIR(int8_t,uint8_t,int)
  IC_INT_PAIR(int16_t,uint16_t,int)
  IC_INT_PAIR(int32_t,uint32_t,uint32_t)
  IC_INT_PAIR(int64_t,uint64_t,uint64_t)
  IC_INT_PAIR(int64_t,uint32_t,int64_t)
  IC_INT_PAIR(int32_t,uint64_t,uint64_t)
  IC_PAIR(float,int,float)
  IC_PAIR(double,int,double)
  IC_PAIR(float,double,double)
  IC_PAIR(double,int64_t,double)
  IC_PAIR(float,uint32_t,float)
  {"types.core.",other},
};
// clang-format on

#undef IC_PROBE
#undef IC_EXPECT
#undef IC_V
#undef IC_UPDATE
#undef IC_BOUNDARY
#undef IC_HI
#undef IC_LO
#undef IC_BASE
#undef IC_NUMBER
#undef IC_INT
#undef IC_FLOAT
#undef IC_PAIR
#undef IC_INT_PAIR
} // namespace detail

constexpr std::size_t count() {
  std::size_t n = 0;
  for (auto &g : detail::groups)
    n += g.entries.size();
  return n;
}

// Only the enumerating parent needs strings. Child processes use numeric
// offsets and never build the name table to run an individual probe.
inline const char *name(std::size_t index) {
  static const auto names = [] {
    std::vector<std::string> result;
    result.reserve(count());
    for (auto &g : detail::groups)
      for (auto &entry : g.entries)
        result.emplace_back(std::string(g.prefix) + entry.condition);
    return result;
  }();
  return index < names.size() ? names[index].c_str() : nullptr;
}

inline unsigned char run(std::size_t index) {
  for (auto &g : detail::groups) {
    if (index < g.entries.size())
      return g.entries[index].test() ? 0 : 10;
    index -= g.entries.size();
  }
  return 2;
}
} // namespace scalar
