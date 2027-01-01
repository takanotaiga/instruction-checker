#pragma once
#include <algorithm>
#include <array>
#include <bitset>
#include <charconv>
#include <compare>
#include <cstddef>
#include <deque>
#include <forward_list>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <list>
#include <map>
#include <memory>
#include <queue>
#include <regex>
#include <set>
#include <span>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace containers {
namespace detail {
using namespace std;
struct Test {
  const char *label;
  bool (*run)();
};
struct Group {
  const char *prefix;
  span<const Test> tests;
};
template <class E, class Fn> bool throws(Fn f) {
  try {
    f();
  } catch (const E &) {
    return true;
  }
  return false;
}

// The local array is constant-initialized: workers need no heap allocations
// for discovery. Each lambda runs in a fresh fixture and returns one verdict.
#define CT(label, ...) {#label, []() -> bool { __VA_ARGS__ }},
#define CR(label, ...) CT(label, return (__VA_ARGS__);)
#define CMP(X, Y)                                                              \
  CR(equal.same, X == X)                                                       \
  CR(equal.different, !(X == Y)) CR(not_equal.different, X != Y)               \
      CR(less.before, X < Y) CR(greater.after, Y > X)                          \
          CR(less_equal.same, X <= X) CR(greater_equal.same, X >= X)           \
              CR(spaceship.before, (X <=> Y) < 0)
#define RETURNS return span<const Test>(tests);
#include "containers/associative.inc"
#include "containers/regex.inc"
#include "containers/sequence.inc"
#include "containers/text.inc"

// Registration follows all definitions.
#include "containers/registry.inc"
#undef CT
#undef CR
#undef CMP
#undef RETURNS
} // namespace detail

inline std::size_t count() {
  std::size_t n = 0;
  for (auto g : detail::groups())
    n += g.tests.size();
  return n;
}
inline const char *name(std::size_t i) {
  static const auto names = [] {
    std::vector<std::string> out;
    out.reserve(count());
    for (auto g : detail::groups())
      for (auto t : g.tests)
        out.emplace_back(std::string("std.container.") + g.prefix + "." +
                         t.label);
    return out;
  }();
  return i < names.size() ? names[i].c_str() : nullptr;
}
inline unsigned char run(std::size_t i) {
  for (auto g : detail::groups()) {
    if (i < g.tests.size())
      return g.tests[i].run() ? 0 : 10;
    i -= g.tests.size();
  }
  return 2;
}
} // namespace containers
