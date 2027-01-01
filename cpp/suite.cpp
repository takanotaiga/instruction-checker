#include <algorithm>
#include <any>
#include <array>
#include <atomic>
#include <barrier>
#include <bit>
#include <bitset>
#include <charconv>
#include <chrono>
#include <cmath>
#include <compare>
#include <complex>
#include <concepts>
#include <condition_variable>
#include <coroutine>
#include <cstdint>
#include <cstring>
#include <deque>
#include <exception>
#include <filesystem>
#include <forward_list>
#include <fstream>
#include <functional>
#include <future>
#include <initializer_list>
#include <iomanip>
#include <ios>
#include <iostream>
#include <iterator>
#include <latch>
#include <limits>
#include <list>
#include <locale>
#include <map>
#include <memory>
#include <memory_resource>
#include <mutex>
#include <new>
#include <numbers>
#include <numeric>
#include <optional>
#include <queue>
#include <random>
#include <ranges>
#include <ratio>
#include <regex>
#include <scoped_allocator>
#include <semaphore>
#include <set>
#include <shared_mutex>
#include <source_location>
#include <span>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <stop_token>
#include <streambuf>
#include <string>
#include <string_view>
#include <syncstream>
#include <system_error>
#include <thread>
#include <tuple>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <valarray>
#include <variant>
#include <vector>
#include <version>
#if __has_include(<format>)
#include <format>
#endif
#include "simd.hpp"
#include "scalars.hpp"
using namespace std;
using namespace std::chrono;
namespace {
struct Point {
  int x, y;
  auto operator<=>(const Point &) const = default;
};
template <integral T> T twice(T x) { return x + x; }
consteval int square(int x) { return x * x; }
constinit int initial = square(3);
struct Task {
  struct promise_type {
    Task get_return_object() { return {}; }
    suspend_never initial_suspend() noexcept { return {}; }
    suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() { terminate(); }
  };
};
Task increment(int &x) {
  ++x;
  co_await suspend_never{};
  ++x;
}
struct Case {
  const char *name;
  unsigned char (*run)();
};
#define CHECK(name, ...) {#name, []() -> unsigned char { return (__VA_ARGS__)() ? 0 : 10; }}
#define SKIP(name) {#name, []() -> unsigned char { return 12; }},
const Case cases[] = {
#include "simd.inc"
#include "scalars.inc"
#include "extra.inc"
    CHECK(language.concepts, []() -> bool { return twice(7) == 14; }),
    CHECK(language.consteval_constinit, []() -> bool { return initial == 9; }),
    CHECK(language.designated_init,
          []() -> bool {
            Point p{.x = 1, .y = 2};
            return p.y == 2;
          }),
    CHECK(language.spaceship, []() -> bool { return (Point{1, 2} <=> Point{1, 3}) < 0; }),
    CHECK(language.coroutine,
          []() -> bool {
            int x = 0;
            increment(x);
            return x == 2;
          }),
    CHECK(language.template_lambda,
          []() -> bool {
            auto f = []<class T>(T a) { return a + a; };
            return f(4) == 8;
          }),
    CHECK(language.char8_t,
          []() -> bool {
            u8string s = u8"あ";
            return s.size() == 3;
          }),
    CHECK(language.using_enum,
          []() -> bool {
            enum class E { a, b };
            using enum E;
            return int(b) == 1;
          }),
    CHECK(language.nttp,
          []() -> bool {
            auto f = []<Point p>() { return p.x; };
            return f.operator()<Point{3, 4}>() == 3;
          }),
    CHECK(language.exceptions,
          []() -> bool {
            int n = 0;
            struct Guard {
              int &n;
              ~Guard() { ++n; }
            };
            try {
              Guard g{n};
              throw 42;
            } catch (int i) {
              return n == 1 && i == 42;
            }
            return false;
          }),
    CHECK(language.rtti,
          []() -> bool {
            struct A {
              virtual ~A() = default;
            };
            struct B : A {};
            B b;
            A *a = &b;
            return dynamic_cast<B *>(a) == &b && typeid(*a) == typeid(B);
          }),
    CHECK(language.virtual_call,
          []() -> bool {
            struct A {
              virtual int f() { return 1; }
            };
            struct B : A {
              int f() override { return 2; }
            } b;
            A &a = b;
            return a.f() == 2;
          }),
    CHECK(language.constexpr_alloc,
          []() -> bool {
            constexpr int n = []() {
              auto p = new int(8);
              int v = *p;
              delete p;
              return v;
            }();
            return n == 8;
          }),
    CHECK(utility.source_location, []() -> bool { return source_location::current().line() > 0; }),
    CHECK(utility.exchange,
          []() -> bool {
            int x = 1;
            return exchange(x, 3) == 1 && x == 3;
          }),
    CHECK(utility.pair,
          []() -> bool {
            auto [a, b] = make_pair(1, 2);
            return a + b == 3;
          }),
    CHECK(utility.tuple, []() -> bool { return apply(plus<>(), make_tuple(2, 4)) == 6; }),
    CHECK(utility.optional,
          []() -> bool {
            optional<int> x;
            x.emplace(2);
            return x.value() == 2;
          }),
    CHECK(utility.variant,
          []() -> bool {
            variant<int, string> x = "abc";
            return visit([](auto &v) { return is_same_v<decay_t<decltype(v)>, string>; }, x);
          }),
    CHECK(utility.any,
          []() -> bool {
            any x = 7;
            return any_cast<int>(x) == 7;
          }),
    CHECK(utility.function,
          []() -> bool {
            function<int(int)> f = bind_front(plus<>(), 3);
            return invoke(f, 4) == 7;
          }),
    CHECK(utility.bitset,
          []() -> bool {
            bitset<8> b(3);
            return b.flip(2).count() == 3;
          }),
    CHECK(
        utility.error_code,
        []() -> bool { return make_error_code(errc::invalid_argument) == errc::invalid_argument; }),
    CHECK(utility.type_index,
          []() -> bool { return type_index(typeid(int)) != type_index(typeid(double)); }),
    CHECK(memory.unique_ptr,
          []() -> bool {
            auto p = make_unique<int>(3);
            auto q = std::move(p);
            return !p && *q == 3;
          }),
    CHECK(memory.shared_ptr,
          []() -> bool {
            auto p = make_shared<int>(9);
            weak_ptr<int> w = p;
            auto q = w.lock();
            p.reset();
            return *q == 9 && q.use_count() == 1;
          }),
    CHECK(memory.pmr,
          []() -> bool {
            pmr::monotonic_buffer_resource r;
            pmr::vector<int> v(&r);
            v.push_back(1);
            return v.front() == 1;
          }),
    CHECK(memory.construct_at,
          []() -> bool {
            allocator<int> a;
            int *p = a.allocate(1);
            construct_at(p, 42);
            int n = *p;
            destroy_at(p);
            a.deallocate(p, 1);
            return n == 42;
          }),
    CHECK(memory.alignment,
          []() -> bool {
            struct alignas(64) X {
              int n;
            };
            auto p = make_unique<X>();
            return reinterpret_cast<uintptr_t>(p.get()) % 64 == 0;
          }),
    CHECK(memory.memcpy,
          []() -> bool {
            char a[4];
            memcpy(a, "abc", 4);
            return strcmp(a, "abc") == 0;
          }),
    CHECK(container.array,
          []() -> bool {
            array a{1, 2};
            a.fill(3);
            return a.at(1) == 3;
          }),
    CHECK(container.vector,
          []() -> bool {
            vector v{1, 2, 3};
            erase_if(v, [](int x) { return x % 2; });
            return v == vector{2};
          }),
    CHECK(container.deque,
          []() -> bool {
            deque d{2};
            d.push_front(1);
            return d.front() == 1;
          }),
    CHECK(container.list,
          []() -> bool {
            list l{3, 1, 1};
            l.sort();
            l.unique();
            return l == list{1, 3};
          }),
    CHECK(container.forward_list,
          []() -> bool {
            forward_list l{1, 2};
            l.reverse();
            return l.front() == 2;
          }),
    CHECK(container.span,
          []() -> bool {
            int a[] = {1, 2};
            span s(a);
            s.subspan(1)[0] = 3;
            return a[1] == 3;
          }),
    CHECK(container.stack,
          []() -> bool {
            stack<int> s;
            s.push(2);
            return s.top() == 2;
          }),
    CHECK(container.queue,
          []() -> bool {
            queue<int> q;
            q.push(1);
            q.push(2);
            q.pop();
            return q.front() == 2;
          }),
    CHECK(container.priority_queue,
          []() -> bool {
            priority_queue<int> q;
            q.push(5);
            q.push(3);
            return q.top() == 5;
          }),
    CHECK(container.set,
          []() -> bool {
            set<int> m;
            m.insert(1);
            m.insert(1);
            return m.contains(1) && m.count(1) == 1;
          }),
    CHECK(container.multiset,
          []() -> bool {
            multiset<int> m;
            m.insert(1);
            m.insert(1);
            return m.contains(1) && m.count(1) == 2;
          }),
    CHECK(container.unordered_set,
          []() -> bool {
            unordered_set<int> m;
            m.insert(1);
            m.insert(1);
            return m.contains(1) && m.count(1) == 1;
          }),
    CHECK(container.unordered_multiset,
          []() -> bool {
            unordered_multiset<int> m;
            m.insert(1);
            m.insert(1);
            return m.contains(1) && m.count(1) == 2;
          }),
    CHECK(container.map,
          []() -> bool {
            map<int, int> m;
            m.emplace(1, 2);
            m.emplace(1, 3);
            return m.contains(1) && m.count(1) == 1;
          }),
    CHECK(container.multimap,
          []() -> bool {
            multimap<int, int> m;
            m.emplace(1, 2);
            m.emplace(1, 3);
            return m.contains(1) && m.count(1) == 2;
          }),
    CHECK(container.unordered_map,
          []() -> bool {
            unordered_map<int, int> m;
            m.emplace(1, 2);
            m.emplace(1, 3);
            return m.contains(1) && m.count(1) == 1;
          }),
    CHECK(container.unordered_multimap,
          []() -> bool {
            unordered_multimap<int, int> m;
            m.emplace(1, 2);
            m.emplace(1, 3);
            return m.contains(1) && m.count(1) == 2;
          }),
    CHECK(text.string,
          []() -> bool {
            string s = "abc";
            s.replace(1, 1, "xy");
            return s == "axyc";
          }),
    CHECK(text.string_view,
          []() -> bool {
            string_view s = "abc";
            return s.starts_with("ab") && s.ends_with("bc");
          }),
    CHECK(text.charconv,
          []() -> bool {
            char b[16];
            auto r = to_chars(b, b + 16, 255, 16);
            int x = 0;
            return r.ec == errc{} && from_chars(b, r.ptr, x, 16).ec == errc{} && x == 255;
          }),
    CHECK(text.regex, []() -> bool { return regex_match("abc42", regex("[a-z]+[0-9]+")); }),
#ifdef __cpp_lib_format
    CHECK(text.format, []() -> bool { return format("{:04}", 42) == "0042"; }),
#else
SKIP(text.format)
#endif
    CHECK(io.stringstream,
          []() -> bool {
            stringstream s;
            s << hex << 255;
            return s.str() == "ff";
          }),
    CHECK(io.locale, []() -> bool { return toupper('a', locale::classic()) == 'A'; }),
    CHECK(io.filesystem,
          []() -> bool { return filesystem::path("a/b/../c").lexically_normal() == "a/c"; }),
    CHECK(io.file_status,
          []() -> bool { return filesystem::is_directory(filesystem::current_path()); }),
#ifdef __cpp_lib_syncbuf
    CHECK(io.syncstream,
          []() -> bool {
            ostringstream s;
            {
              osyncstream out(s);
              out << "ok";
            }
            return s.str() == "ok";
          }),
#else
SKIP(io.syncstream)
#endif
    CHECK(time.steady_clock,
          []() -> bool {
            auto t = steady_clock::now();
            return steady_clock::now() >= t;
          }),
    CHECK(time.duration, []() -> bool { return duration_cast<milliseconds>(2s) == 2000ms; }),
    CHECK(time.calendar,
          []() -> bool {
            return year_month_day{2024y / February / 29}.ok() &&
                   !year_month_day{2023y / February / 29}.ok();
          }),
    CHECK(numeric.random,
          []() -> bool {
            mt19937 g(5489);
            return g() == 3499211612u;
          }),
    CHECK(numeric.complex, []() -> bool { return abs(complex<double>(3, 4)) == 5; }),
    CHECK(numeric.valarray,
          []() -> bool {
            valarray<int> a{1, 2, 3};
            return (a * 2).sum() == 12;
          }),
    CHECK(numeric.bit_cast, []() -> bool { return bit_cast<uint32_t>(1.0f) == 0x3f800000; }),
    CHECK(numeric.midpoint,
          []() -> bool { return midpoint(INT32_MAX, INT32_MAX - 2) == INT32_MAX - 1; }),
    CHECK(numeric.lerp, []() -> bool { return lerp(2., 6., 0.25) == 3.; }),
    CHECK(numeric.constants, []() -> bool { return abs(sin(numbers::pi)) < 1e-12; }),
    CHECK(numeric.popcount, []() -> bool { return std::popcount(7u) == 3; }),
    CHECK(numeric.countl_zero, []() -> bool { return std::countl_zero(uint32_t(1)) == 31; }),
    CHECK(numeric.countr_zero, []() -> bool { return std::countr_zero(8u) == 3; }),
    CHECK(numeric.bit_width, []() -> bool { return std::bit_width(7u) == 3; }),
    CHECK(numeric.bit_floor, []() -> bool { return std::bit_floor(7u) == 4; }),
    CHECK(numeric.bit_ceil, []() -> bool { return std::bit_ceil(7u) == 8; }),
    CHECK(numeric.rotl, []() -> bool { return std::rotl(2u, 2) == 8; }),
    CHECK(numeric.rotr, []() -> bool { return std::rotr(8u, 2) == 2; }),
    CHECK(numeric.gcd, []() -> bool { return std::gcd(12, 18) == 6; }),
    CHECK(numeric.lcm, []() -> bool { return std::lcm(12, 18) == 36; }),
    CHECK(numeric.sqrt, []() -> bool { return std::sqrt(16.) == 4; }),
    CHECK(numeric.fma, []() -> bool { return std::fma(2., 3., 4.) == 10; }),
    CHECK(numeric.hypot, []() -> bool { return std::hypot(3., 4.) == 5; }),
    CHECK(numeric.exp2, []() -> bool { return std::exp2(3.) == 8; }),
    CHECK(numeric.log2, []() -> bool { return std::log2(8.) == 3; }),
    CHECK(numeric.pow, []() -> bool { return std::pow(2., 3.) == 8; }),
    CHECK(numeric.floor, []() -> bool { return std::floor(2.5) == 2; }),
    CHECK(numeric.ceil, []() -> bool { return std::ceil(2.5) == 3; }),
    CHECK(numeric.round, []() -> bool { return std::round(2.5) == 3; }),
    CHECK(numeric.trunc, []() -> bool { return std::trunc(-2.5) == -2; }),
    CHECK(numeric.fmod, []() -> bool { return std::fmod(7., 3.) == 1; }),
    CHECK(numeric.copysign, []() -> bool { return std::copysign(2., -1.) == -2; }),
    CHECK(ranges.views,
          []() -> bool {
            vector v{1, 2, 3, 4};
            auto r = v | views::filter([](int x) { return x % 2 == 0; }) |
                     views::transform([](int x) { return x * x; });
            return ranges::equal(r, array{4, 16});
          }),
    CHECK(ranges.iota,
          []() -> bool {
            return ranges::equal(views::iota(1, 5) | views::reverse | views::take(2), array{4, 3});
          }),
    CHECK(ranges.sort,
          []() -> bool {
            vector v{3, 2, 1};
            ranges::sort(v);
            return v == vector{1, 2, 3};
          }),
    CHECK(algorithm.sort,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            sort(b, e);
            return v == vector{1, 2, 3};
          }),
    CHECK(algorithm.stable_sort,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            stable_sort(b, e);
            return is_sorted(b, e);
          }),
    CHECK(algorithm.reverse,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            reverse(b, e);
            return v == vector{2, 1, 3};
          }),
    CHECK(algorithm.rotate,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            rotate(b, b + 1, e);
            return v == vector{1, 2, 3};
          }),
    CHECK(algorithm.find,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            return find(b, e, 1) == b + 1;
          }),
    CHECK(algorithm.count,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            return count(b, e, 2) == 1;
          }),
    CHECK(algorithm.minmax_element,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            return minmax_element(b, e) == pair{b + 1, b};
          }),
    CHECK(algorithm.all_of,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            return all_of(b, e, [](int x) { return x > 0; });
          }),
    CHECK(algorithm.accumulate,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            return accumulate(b, e, 0) == 6;
          }),
    CHECK(algorithm.reduce,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            return reduce(b, e) == 6;
          }),
    CHECK(algorithm.transform_reduce,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            return transform_reduce(b, e, b, 0) == 14;
          }),
    CHECK(algorithm.inclusive_scan,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            inclusive_scan(b, e, b);
            return v == vector{3, 4, 6};
          }),
    CHECK(algorithm.exclusive_scan,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            exclusive_scan(b, e, b, 0);
            return v == vector{0, 3, 4};
          }),
    CHECK(algorithm.iota,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            iota(b, e, 1);
            return v == vector{1, 2, 3};
          }),
    CHECK(algorithm.partition,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            return partition(b, e, [](int x) { return x < 3; }) == b + 2;
          }),
    CHECK(algorithm.binary_search,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            sort(b, e);
            return binary_search(b, e, 2);
          }),
    CHECK(algorithm.lower_bound,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            sort(b, e);
            return lower_bound(b, e, 2) == b + 1;
          }),
    CHECK(algorithm.nth_element,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            nth_element(b, b + 1, e);
            return v[1] == 2;
          }),
    CHECK(algorithm.make_heap,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            make_heap(b, e);
            return is_heap(b, e);
          }),
    CHECK(algorithm.next_permutation,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            next_permutation(b, e);
            return v == vector{3, 2, 1};
          }),
    CHECK(algorithm.transform,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            transform(b, e, b, negate<>());
            return v == vector{-3, -1, -2};
          }),
    CHECK(algorithm.copy,
          []() -> bool {
            vector v{3, 1, 2};
            auto b = v.begin(), e = v.end();
            vector<int> w;
            copy(b, e, back_inserter(w));
            return w == v;
          }),
    CHECK(thread.atomic,
          []() -> bool {
            atomic<int> a{1};
            int expected = 1;
            return a.compare_exchange_strong(expected, 3) && a.fetch_add(2) == 3 && a.load() == 5;
          }),
#ifdef __cpp_lib_atomic_ref
    CHECK(thread.atomic_ref,
          []() -> bool {
            alignas(atomic_ref<int>::required_alignment) int n = 1;
            atomic_ref<int> a(n);
            return ++a == 2;
          }),
#else
SKIP(thread.atomic_ref)
#endif
    CHECK(thread.mutex,
          []() -> bool {
            mutex m;
            int n = 0;
            auto f = [&] {
              for (int i = 0; i < 100; ++i) {
                lock_guard l(m);
                ++n;
              }
            };
            thread t(f);
            f();
            t.join();
            return n == 200;
          }),
    CHECK(thread.future,
          []() -> bool {
            auto f = async(launch::async, [] { return 42; });
            return f.get() == 42;
          }),
    CHECK(thread.condition_variable,
          []() -> bool {
            mutex m;
            condition_variable cv;
            bool ready = false;
            thread t([&] {
              lock_guard l(m);
              ready = true;
              cv.notify_one();
            });
            unique_lock l(m);
            cv.wait(l, [&] { return ready; });
            l.unlock();
            t.join();
            return ready;
          }),
    CHECK(thread.tls,
          []() -> bool {
            static thread_local int n = 1;
            thread t([] { n = 2; });
            t.join();
            return n == 1;
          }),
#ifdef __cpp_lib_jthread
    CHECK(thread.jthread,
          []() -> bool {
            bool stopped = false;
            jthread t([&](stop_token s) {
              while (!s.stop_requested())
                this_thread::yield();
              stopped = true;
            });
            t.request_stop();
            t.join();
            return stopped;
          }),
#else
SKIP(thread.jthread)
#endif
    CHECK(thread.latch,
          []() -> bool {
            latch l(1);
            int n = 0;
            thread t([&] {
              n = 2;
              l.count_down();
            });
            l.wait();
            t.join();
            return n == 2;
          }),
    CHECK(thread.barrier,
          []() -> bool {
            int n = 0;
            barrier sync(2, [&]() noexcept { ++n; });
            thread t([&] { sync.arrive_and_wait(); });
            sync.arrive_and_wait();
            t.join();
            return n == 1;
          }),
    CHECK(thread.semaphore,
          []() -> bool {
            binary_semaphore s(0);
            thread t([&] { s.release(); });
            s.acquire();
            t.join();
            return !s.try_acquire();
          }),
    CHECK(thread.atomic_wait,
          []() -> bool {
            atomic<int> n{0};
            thread t([&] {
              n.store(1);
              n.notify_one();
            });
            n.wait(0);
            t.join();
            return n.load() == 1;
          }),
};
} // namespace
extern "C" const char *cpp_name(size_t i) noexcept {
  return i < size(cases) ? cases[i].name : nullptr;
}
extern "C" unsigned char cpp_run(size_t i) noexcept {
  if (i >= size(cases))
    return 2;
  try {
    return cases[i].run();
  } catch (...) {
    return 11;
  }
}
