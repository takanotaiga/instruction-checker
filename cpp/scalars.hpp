#pragma once
#include <cmath>
#include <limits>
#include <type_traits>

namespace scalar {
// Load operands at runtime. Narrow integer expressions follow C++ promotions.
template <class T> bool arithmetic() {
  volatile T x = 23, y = 5;
  T a = x, b = y;
  if (a + b != 28 || a - b != 18 || a * b != 115)
    return false;
  if constexpr (std::is_integral_v<T>) {
    if (a / b != 4 || a % b != 3)
      return false;
    if constexpr (std::is_signed_v<T>) {
      volatile T neg = -23;
      if (neg / b != -4 || neg % b != -3 || neg * b != -115)
        return false;
    }
  } else {
    volatile T n = -7;
    if (n / b != T(-1.4L) || a / b != T(4.6L) || n * b != -35)
      return false;
  }
  T c = a;
  c += b;
  c -= b;
  c *= b;
  c /= b;
  return c == a && ++c == 24 && --c == 23;
}
template <class T> bool comparison() {
  volatile T x = 23, y = 5;
  T a = x, b = y;
  return a > b && b < a && a >= b && b <= a && a != b && a == x && !(a < b) &&
         !(a == b);
}
template <class T> bool conversion() {
  volatile T x = 23;
  if (static_cast<int>(x) != 23 || static_cast<T>(static_cast<double>(x)) != x)
    return false;
  if constexpr (std::is_floating_point_v<T>) {
    volatile T f = -3.75;
    return static_cast<int>(f) == -3;
  } else if constexpr (std::is_signed_v<T>) {
    volatile T n = -1;
    using U = std::make_unsigned_t<T>;
    return static_cast<U>(n) == std::numeric_limits<U>::max() &&
           static_cast<long long>(n) == -1;
  } else {
    volatile T m = std::numeric_limits<T>::max();
    return static_cast<T>(m + 1) == 0;
  }
}
template <class T> bool bits() {
  volatile T x = 0x53, y = 0x36;
  T a = x, b = y;
  if ((a & b) != 0x12 || (a | b) != 0x77 || (a ^ b) != 0x65 ||
      static_cast<T>(~a) != static_cast<T>(-84))
    return false;
  constexpr int shift = std::numeric_limits<T>::digits - 1;
  volatile T one = 1;
  T high = static_cast<T>(one << shift);
  if (high != std::numeric_limits<T>::max() / 2 + 1 || (high >> shift) != 1)
    return false;
  if constexpr (std::is_signed_v<T>) {
    volatile T n = -7;
    return (n >> 1) == -4;
  }
  return true;
}
template <class T> bool wide_arithmetic() {
  volatile T x = std::numeric_limits<T>::max() / 4, y = 3;
  T a = x, b = y;
  T product = static_cast<T>(a * b);
  return product == std::numeric_limits<T>::max() - a - 3 && product / b == a &&
         product % b == 0 && product - a == a + a;
}
} // namespace scalar

namespace scalar {
template <class T> bool special_values() {
  volatile T nan = std::numeric_limits<T>::quiet_NaN();
  volatile T infinity = std::numeric_limits<T>::infinity();
  volatile T zero = -T(0);
  return std::isnan(nan + 1) && !(nan == nan) && std::isinf(infinity * 2) &&
         infinity > std::numeric_limits<T>::max() && zero == 0 && std::signbit(zero);
}
} // namespace scalar
