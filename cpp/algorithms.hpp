#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <compare>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iterator>
#include <limits>
#include <list>
#include <memory>
#include <numbers>
#include <numeric>
#include <random>
#include <ranges>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <version>
#if __has_include(<execution>)
#include <execution>
#endif

namespace alg {
using std::size_t;
namespace detail {
struct Test { const char *name; bool (*check)(); };
using Row = std::array<int, 4>;
constexpr auto even = [](int x){return x%2==0;};
constexpr auto positive = [](int x){return x>0;};
constexpr auto twice = [](int x){return x*2;};
constexpr auto inc = [](int& x){++x;};
constexpr auto nine = []{return 9;};
constexpr auto less = std::less<int>{};
constexpr auto same = std::equal_to<int>{};
constexpr auto plus = std::plus<int>{};
constexpr auto times = std::multiplies<int>{};

template<class T> bool close(T got, T expected) {
  return std::abs(got - expected) <= 128*std::numeric_limits<T>::epsilon()*
         std::max(T(1),std::abs(expected));
}

// Each row is a self-contained fixture. The overload matrices below expand
// the same inputs and oracle for each supported invocation form.
#define ALG_FIXTURE \
  [[maybe_unused]] Row a{1,2,3,4}, z{3,4,5,6}, r{}, q{}; \
  [[maybe_unused]] int *b=a.data(), *e=b+4, *c=z.data(), *d=c+4, *out=r.data(); \
  [[maybe_unused]] std::array<int,8> m{};

#define ALG_ENTRY(label, ...) {label, +[]()->bool{__VA_ARGS__}},
#define ALG_ROW(op, cond, ...) ALG_ENTRY(ALG_PREFIX #op ".int." #cond, ALG_FIXTURE __VA_ARGS__)
#define ALG_SKIP(op, cond, ...) {ALG_PREFIX #op ".int." #cond, nullptr},

struct DefaultValue { int value=7; };
struct Destruction {
  explicit Destruction(bool* p):flag(p){}
  ~Destruction(){*flag=true;}
  bool* flag;
};
template<const auto& policy,bool left>
constexpr auto shift_test() -> bool(*)() {
  if constexpr(left && requires(int* p){ std::shift_left(policy,p,p,1); }) {
    return +[](){Row a{1,2,3,4};
      auto x=std::shift_left(policy,a.begin(),a.end(),2);
      return x==a.begin()+2&&a[0]==3&&a[1]==4;};
  } else if constexpr(!left && requires(int* p){ std::shift_right(policy,p,p,1); }) {
    return +[](){Row a{1,2,3,4};
      auto x=std::shift_right(policy,a.begin(),a.end(),2);
      return x==a.begin()+2&&a[2]==1&&a[3]==2;};
  } else return nullptr;
}
inline constexpr Test tests[]={
#define ALG_PREFIX "std.algorithm."
#define ALG_CALL(op, ...) std::op(__VA_ARGS__)
#define ALG_INPUT b,e
#define ALG_SECOND c,d
#define ALG_PAIR c
#define ALG_SHARED ALG_ROW
#define ALG_CLASSIC ALG_ROW
#define ALG_SEQ_ONLY ALG_ROW
#define ALG_ORDINARY ALG_ROW
#define ALG_RANGES(...)
#include "algorithms/matrix.inc"
#undef ALG_PREFIX
#undef ALG_CALL
#undef ALG_SEQ_ONLY
#undef ALG_ORDINARY

#define ALG_SEQ_ONLY(...)
#define ALG_ORDINARY(...)
#if defined(__cpp_lib_parallel_algorithm)
#define ALG_CALL(op, ...) std::op(std::execution::ALG_POLICY, __VA_ARGS__)
#else
#undef ALG_SHARED
#undef ALG_CLASSIC
#define ALG_SHARED ALG_SKIP
#define ALG_CLASSIC ALG_SKIP
#endif
#define ALG_PREFIX "std.execution.seq."
#define ALG_POLICY seq
#include "algorithms/matrix.inc"
#include "algorithms/policy.inc"
#undef ALG_PREFIX
#undef ALG_POLICY
#define ALG_PREFIX "std.execution.par."
#define ALG_POLICY par
#include "algorithms/matrix.inc"
#include "algorithms/policy.inc"
#undef ALG_PREFIX
#undef ALG_POLICY
#define ALG_PREFIX "std.execution.par_unseq."
#define ALG_POLICY par_unseq
#include "algorithms/matrix.inc"
#include "algorithms/policy.inc"
#undef ALG_PREFIX
#undef ALG_POLICY
#if !defined(__cpp_lib_execution) || __cpp_lib_execution < 201902L
#define ALG_UNSEQ_MISSING
#undef ALG_SHARED
#undef ALG_CLASSIC
#define ALG_SHARED ALG_SKIP
#define ALG_CLASSIC ALG_SKIP
#endif
#define ALG_PREFIX "std.execution.unseq."
#define ALG_POLICY unseq
#include "algorithms/matrix.inc"
#include "algorithms/policy.inc"
#undef ALG_PREFIX
#undef ALG_POLICY
#undef ALG_UNSEQ_MISSING
#undef ALG_CALL
#undef ALG_SHARED
#undef ALG_CLASSIC
#undef ALG_ORDINARY
#undef ALG_RANGES
#undef ALG_PAIR

#define ALG_SHARED ALG_ROW
#define ALG_CLASSIC(...)
#define ALG_ORDINARY ALG_ROW
#define ALG_RANGES ALG_ROW
#define ALG_CALL(op, ...) std::ranges::op(__VA_ARGS__)
#define ALG_PREFIX "std.ranges.iterator."
#define ALG_PAIR c,d
#include "algorithms/matrix.inc"
#undef ALG_PREFIX
#undef ALG_PAIR
#undef ALG_INPUT
#undef ALG_SECOND
#define ALG_PREFIX "std.ranges.range."
#define ALG_INPUT a
#define ALG_SECOND z
#define ALG_PAIR z
#include "algorithms/matrix.inc"
#undef ALG_PREFIX
#undef ALG_INPUT
#undef ALG_SECOND
#undef ALG_PAIR
#undef ALG_SHARED
#undef ALG_CLASSIC
#undef ALG_SEQ_ONLY
#undef ALG_ORDINARY
#undef ALG_RANGES
#undef ALG_CALL
#undef ALG_SKIP
#undef ALG_ROW
#undef ALG_FIXTURE
#include "algorithms/iteration.inc"
#include "algorithms/bits.inc"
#include "algorithms/math.inc"
#undef ALG_ENTRY
};
} // namespace detail
inline size_t count() { return std::size(detail::tests); }
inline const char* name(size_t i) { return i<count()?detail::tests[i].name:nullptr; }
inline unsigned char run(size_t i){
  if(i>=count())return 2;
  auto fn=detail::tests[i].check;
  if(!fn)return 12;
  return fn()?0:10;
}
} // namespace alg
