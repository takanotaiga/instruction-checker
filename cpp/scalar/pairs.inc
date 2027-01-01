// Included inside scalar::detail. Keep names separate from generated code:
// different spellings of the same ABI type share one dispatch function.
namespace pairs {

enum Op {
  assign, add_assign, sub_assign, mul_assign, div_assign, add, sub, mul, divide,
  conditional, equal, not_equal, less, less_equal, greater, greater_equal,
  logical_and, logical_or, comma,
  mod_assign, and_assign, or_assign, xor_assign, left_assign, right_assign,
  shift_left, shift_right, mod, bit_and, bit_or, bit_xor,
  less_negative, greater_negative, equal_max, add_negative, sub_negative,
  mul_negative, div_negative, mod_negative, spaceship
};
inline constexpr const char *suffix[] = {
  "assign.normal", "add_assign.normal", "sub_assign.normal", "mul_assign.normal",
  "div_assign.normal", "add.normal", "sub.normal", "mul.normal", "div.normal",
  "conditional.common_type", "equal.normal", "not_equal.normal", "less.normal",
  "less_equal.normal", "greater.normal", "greater_equal.normal",
  "logical_and.normal", "logical_or.normal", "comma.sequence",
  "mod_assign.normal", "and_assign.normal", "or_assign.normal", "xor_assign.normal",
  "shift_left_assign.normal", "shift_right_assign.normal", "shift_left.normal",
  "shift_right.normal", "mod.normal", "bit_and.normal", "bit_or.normal", "bit_xor.normal",
  "less.negative_vs_unsigned", "greater.negative_vs_unsigned", "equal.negative_vs_max",
  "add.negative_vs_unsigned", "sub.negative_vs_unsigned", "mul.negative_vs_unsigned",
  "div.negative_vs_unsigned", "mod.negative_vs_unsigned", "spaceship.less"
};
static_assert(std::size(suffix)==spaceship+1);

template<class L, class R> constexpr bool both_integral = std::is_integral_v<L> && std::is_integral_v<R>;
template<class L, class R> constexpr bool negative = both_integral<L,R> &&
    std::is_signed_v<L> && std::is_unsigned_v<R> && !std::is_same_v<R,bool>;

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-compare"
#if defined(__clang__)
#if __has_warning("-Wcharacter-conversion")
#pragma clang diagnostic ignored "-Wcharacter-conversion"
#endif
#else
#pragma GCC diagnostic ignored "-Wint-in-bool-context"
#endif
#endif

// The ordinary arithmetic result is checked against the common type of the
// promoted operands. Shifts promote independently. Conditional expressions
// preserve identical narrow types when two labels denote the same ABI type.
template<class L, class R> bool test(Op op) {
  using P = decltype(+L{});
  using C = std::common_type_t<P,decltype(+R{})>;
  constexpr int x=std::is_same_v<L,bool>?1:6, y=std::is_same_v<R,bool>?1:2;
  constexpr C quotient = std::is_floating_point_v<C> && x==1 ? C(0.5) : C(x/y);
  L a=read<L>(x);
  R b=read<R>(y);
#define IC_STORE(symbol, answer) { L& result=(a symbol b);return &result==&a && a==L(answer); }
#define IC_BINARY(symbol, answer) return std::is_same_v<decltype(a symbol b),C> && (a symbol b)==C(answer)
  switch(op){
    case assign: IC_STORE(=,y)
    case add_assign: IC_STORE(+=,x+y)
    case sub_assign: IC_STORE(-=,x-y)
    case mul_assign: IC_STORE(*=,x*y)
    case div_assign: IC_STORE(/=,quotient)
    case add: IC_BINARY(+,x+y);
    case sub: IC_BINARY(-,x-y);
    case mul: IC_BINARY(*,x*y);
    case divide: IC_BINARY(/,quotient);
    case conditional: {
      auto selected=read<bool>(false)?a:b;
      return std::is_same_v<decltype(selected),std::common_type_t<L,R>> && selected==y;
    }
    case equal: return read<L>(1)==read<R>(1);
    case not_equal: return read<L>(0)!=read<R>(1);
    case less: return read<L>(0)<read<R>(1);
    case less_equal: return read<L>(1)<=read<R>(1);
    case greater: return read<L>(1)>read<R>(0);
    case greater_equal: return read<L>(1)>=read<R>(1);
    case logical_and: return a && b;
    case logical_or: return read<L>(0) || b;
    case comma: {
      R& result=(a=read<L>(0),b);
      return &result==&b && a==0 && result==y;
    }
    case spaceship:
      if constexpr(requires { a <=> b; }) return (read<L>(0)<=>read<R>(1))<0;
      return false;
    default: break;
  }
  if constexpr(both_integral<L,R>) {
    switch(op){
      case mod_assign: IC_STORE(%=,x%y)
      case and_assign: IC_STORE(&=,x&y)
      case or_assign: IC_STORE(|=,x|y)
      case xor_assign: IC_STORE(^=,x^y)
      case left_assign: IC_STORE(<<=,x<<y)
      case right_assign: IC_STORE(>>=,x>>y)
      case shift_left: return std::is_same_v<decltype(a<<b),P> && (a<<b)==P(x<<y);
      case shift_right: return std::is_same_v<decltype(a>>b),P> && (a>>b)==P(x>>y);
      case mod: IC_BINARY(%,x%y);
      case bit_and: IC_BINARY(&,x&y);
      case bit_or: IC_BINARY(|,x|y);
      case bit_xor: IC_BINARY(^,x^y);
      default: break;
    }
  }
#undef IC_STORE
#undef IC_BINARY
  if constexpr(negative<L,R>) {
    a=read<L>(-1);
    switch(op){
      case less_negative: return (a<b)==std::is_signed_v<C>;
      case greater_negative: return (a>b)==std::is_unsigned_v<C>;
      case equal_max: return (a==read<R>(std::numeric_limits<R>::max()))==
          (std::is_unsigned_v<C> && sizeof(C)==sizeof(R));
      case add_negative: return a+b==C(1);
      case sub_negative: return a-b==C(-3);
      case mul_negative: return a*b==C(-2);
      case div_negative: return a/b==(std::is_unsigned_v<C>?std::numeric_limits<C>::max()/2:0);
      case mod_negative: return a%b==C(std::is_unsigned_v<C>?1:-1);
      default: break;
    }
  }
  return false;
}

struct Pair {
  const char *lhs;
  const char *rhs;
  std::size_t base;
  bool three_way;
  bool (*check)(Op);
  constexpr std::size_t size() const {return base + three_way;}
  constexpr Op operation(std::size_t i) const {return i==base ? spaceship : static_cast<Op>(i);}
};

template<class A, class B> constexpr Pair make_pair() {
  using L=typename A::type;
  using R=typename B::type;
  if constexpr(std::is_same_v<A,B>) return {};
  else return { A::label,B::label,
                negative<L,R> ? spaceship : both_integral<L,R> ? less_negative : mod_assign,
                requires(L a,R b){a<=>b;}, test<L,R> };
}
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

#define IC_FUNDAMENTAL(kind,T,id) struct tag_##id { using type=T; static constexpr auto label=#id; };
#define IC_EXACT IC_FUNDAMENTAL
#define IC_ALIAS IC_FUNDAMENTAL
#include "types.inc"
#undef IC_FUNDAMENTAL

template<class... T> struct Tags {};
template<class A,class... B> constexpr auto row(Tags<B...>) {
  return std::array{make_pair<A,B>()...};
}
template<class... T> constexpr auto make_matrix(Tags<void,T...>){
  return std::array{row<T>(Tags<T...>{})...};
}
#define IC_FUNDAMENTAL(kind,T,id) ,tag_##id
inline constexpr auto matrix = make_matrix(Tags<void
#include "types.inc"
>{});
#undef IC_FUNDAMENTAL
#undef IC_EXACT
#undef IC_ALIAS

constexpr std::size_t compute_count() {
  std::size_t n=0;
  for(auto &line:matrix)
    for(auto &pair:line)n+=pair.size();
  return n;
}
inline constexpr std::size_t matrix_size = compute_count();
constexpr std::size_t count() { return matrix_size; }
inline void append_names(std::vector<std::string>& names) {
  for(auto &line:matrix)
    for(auto &pair:line)
      for(std::size_t i=0;i<pair.size();++i)
        names.emplace_back(std::string("types.")+pair.lhs+"."+pair.rhs+"."+suffix[pair.operation(i)]);
}
inline unsigned char run(std::size_t index) {
  for(auto &line:matrix)
    for(auto &pair:line) {
      if(index<pair.size()) return pair.check(pair.operation(index)) ? 0 : 10;
      index-=pair.size();
    }
  return 2;
}
} // namespace pairs
