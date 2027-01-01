    CHECK(ranges.join,
          []() -> bool {
            vector<vector<int>> x{{1}, {}, {2}};
            return ranges::equal(x | views::join, array{1, 2});
          }),
    CHECK(ranges.drop,
          []() -> bool {
            array v{1, 2, 3};
            return ranges::equal(v | views::drop(1), array{2, 3});
          }),
    CHECK(ranges.take_while,
          []() -> bool {
            array v{1, 2, 3};
            return ranges::equal(v | views::take_while([](int x) { return x < 3; }), array{1, 2});
          }),
    CHECK(ranges.drop_while,
          []() -> bool {
            array v{1, 2, 3};
            return ranges::equal(v | views::drop_while([](int x) { return x < 3; }), array{3});
          }),
    CHECK(ranges.keys,
          []() -> bool {
            map<int, int> m{{1, 2}};
            return ranges::equal(m | views::keys, array{1});
          }),
    CHECK(ranges.values,
          []() -> bool {
            map<int, int> m{{1, 2}};
            return ranges::equal(m | views::values, array{2});
          }),
    CHECK(ranges.single, []() -> bool { return ranges::equal(views::single(9), array{9}); }),
    CHECK(ranges.counted,
          []() -> bool {
            array v{1, 2, 3};
            return ranges::equal(views::counted(v.begin(), 2), array{1, 2});
          }),
    CHECK(ranges.subrange,
          []() -> bool {
            array v{1, 2, 3};
            ranges::subrange r(v.begin(), v.end());
            return r.advance(1).front() == 2 && r.size() == 2;
          }),
    CHECK(ranges.projection,
          []() -> bool {
            array a{pair{1, 20}, pair{2, 10}};
            ranges::sort(a, {}, &pair<int, int>::second);
            return a.front().first == 2;
          }),
    CHECK(ranges.find_if,
          []() -> bool {
            array v{1, 2, 3};
            return ranges::find_if(v, [](int x) { return x % 2 == 0; }) == v.begin() + 1;
          }),
    CHECK(ranges.any_of,
          []() -> bool {
            array v{1, 2, 3};
            return ranges::any_of(v, [](int x) { return x == 1; });
          }),
    CHECK(ranges.none_of,
          []() -> bool {
            array v{1, 2, 3};
            return ranges::none_of(v, [](int x) { return x == 0; });
          }),
    CHECK(ranges.count_if,
          []() -> bool {
            array v{1, 2, 3};
            return ranges::count_if(v, [](int x) { return x % 2 == 1; }) == 2;
          }),
    CHECK(ranges.search,
          []() -> bool {
            array v{1, 2, 3};
            return ranges::search(v, array{2, 3}).begin() == v.begin() + 1;
          }),
    CHECK(ranges.search_n,
          []() -> bool {
            array v{1, 2, 3};
            v[2] = 2;
            return ranges::search_n(v, 2, 2).begin() == v.begin() + 1;
          }),
    CHECK(ranges.adjacent_find,
          []() -> bool {
            array v{1, 2, 3};
            v[2] = 2;
            return ranges::adjacent_find(v) == v.begin() + 1;
          }),
    CHECK(ranges.mismatch,
          []() -> bool {
            array v{1, 2, 3};
            return ranges::mismatch(v, array{1, 2, 4}).in1 == v.begin() + 2;
          }),
    CHECK(ranges.lexicographical_compare,
          []() -> bool {
            array v{1, 2, 3};
            return ranges::lexicographical_compare(array{1, 2}, v);
          }),
    CHECK(ranges.equal_range,
          []() -> bool {
            array v{1, 2, 3};
            v[2] = 2;
            return ranges::equal_range(v, 2).size() == 2;
          }),
    CHECK(ranges.upper_bound,
          []() -> bool {
            array v{1, 2, 3};
            return ranges::upper_bound(v, 2) == v.begin() + 2;
          }),
    CHECK(ranges.unique,
          []() -> bool {
            array v{1, 2, 3};
            v[2] = 2;
            return ranges::unique(v).begin() == v.begin() + 2;
          }),
    CHECK(ranges.remove,
          []() -> bool {
            array v{1, 2, 3};
            return ranges::remove(v, 2).begin() == v.begin() + 2 && v[1] == 3;
          }),
    CHECK(ranges.replace,
          []() -> bool {
            array v{1, 2, 3};
            ranges::replace(v, 2, 9);
            return v == array{1, 9, 3};
          }),
    CHECK(ranges.copy_if,
          []() -> bool {
            array v{1, 2, 3};
            vector<int> out;
            ranges::copy_if(v, back_inserter(out), [](int x) { return x > 1; });
            return out == vector{2, 3};
          }),
    CHECK(ranges.generate,
          []() -> bool {
            array v{1, 2, 3};
            ranges::generate(v, [i = 4]() mutable { return ++i; });
            return v == array{5, 6, 7};
          }),
    CHECK(ranges.for_each,
          []() -> bool {
            array v{1, 2, 3};
            ranges::for_each(v, [](int &x) { x *= 2; });
            return v == array{2, 4, 6};
          }),
    CHECK(ranges.swap_ranges,
          []() -> bool {
            array v{1, 2, 3};
            array w{9};
            ranges::swap_ranges(v, w);
            return v == array{9, 2, 3} && w.front() == 1;
          }),
    CHECK(ranges.partial_sort,
          []() -> bool {
            array v{1, 2, 3};
            ranges::partial_sort(v, v.begin() + 2, greater<>());
            return v[0] == 3 && v[1] == 2;
          }),
    CHECK(ranges.stable_partition,
          []() -> bool {
            array v{1, 2, 3};
            ranges::stable_partition(v, [](int x) { return x % 2 == 0; });
            return v == array{2, 1, 3};
          }),
    CHECK(ranges.is_permutation,
          []() -> bool {
            array v{1, 2, 3};
            return ranges::is_permutation(v, array{2, 1, 3});
          }),
    CHECK(ranges.prev_permutation,
          []() -> bool {
            array v{1, 2, 3};
            v = {2, 1, 3};
            return ranges::prev_permutation(v).found && v == array{1, 3, 2};
          }),
    CHECK(ranges.includes,
          []() -> bool {
            array v{1, 2, 3};
            return ranges::includes(v, array{1, 3});
          }),
    CHECK(ranges.merge,
          []() -> bool {
            vector<int> v;
            ranges::merge(array{1, 2}, array{2, 3}, back_inserter(v));
            return v == vector{1, 2, 2, 3};
          }),
    CHECK(ranges.set_union,
          []() -> bool {
            vector<int> v;
            ranges::set_union(array{1, 2}, array{2, 3}, back_inserter(v));
            return v == vector{1, 2, 3};
          }),
    CHECK(ranges.set_intersection,
          []() -> bool {
            vector<int> v;
            ranges::set_intersection(array{1, 2}, array{2, 3}, back_inserter(v));
            return v == vector{2};
          }),
    CHECK(ranges.set_difference,
          []() -> bool {
            vector<int> v;
            ranges::set_difference(array{1, 2}, array{2, 3}, back_inserter(v));
            return v == vector{1};
          }),
    CHECK(ranges.set_symmetric_difference,
          []() -> bool {
            vector<int> v;
            ranges::set_symmetric_difference(array{1, 2}, array{2, 3}, back_inserter(v));
            return v == vector{1, 3};
          }),

    CHECK(algorithm.partial_sum,
          []() -> bool {
            array v{2, 3, 5};
            partial_sum(v.begin(), v.end(), v.begin());
            return v == array{2, 5, 10};
          }),
    CHECK(algorithm.adjacent_difference,
          []() -> bool {
            array v{2, 5, 10};
            adjacent_difference(v.begin(), v.end(), v.begin());
            return v == array{2, 3, 5};
          }),
    CHECK(algorithm.inner_product,
          []() -> bool {
            array v{1, 2, 3};
            return inner_product(v.begin(), v.end(), v.begin(), 0) == 14;
          }),
    CHECK(algorithm.clamp, []() -> bool { return clamp(12, 1, 9) == 9 && clamp(-1, 1, 9) == 1; }),

    CHECK(thread.atomic_flag,
          []() -> bool {
            atomic_flag flag{};
            bool first = flag.test_and_set();
            bool second = flag.test_and_set();
            flag.clear();
            return !first && second && !flag.test_and_set();
          }),
    CHECK(thread.call_once,
          []() -> bool {
            once_flag flag;
            int n = 0;
            auto f = [&] { call_once(flag, [&] { ++n; }); };
            thread t(f);
            f();
            t.join();
            return n == 1;
          }),
    CHECK(thread.shared_mutex,
          []() -> bool {
            shared_mutex m;
            int n = 0;
            {
              unique_lock lock(m);
              n = 42;
            }
            shared_lock lock(m);
            return lock.owns_lock() && n == 42;
          }),
    CHECK(thread.scoped_lock,
          []() -> bool {
            mutex a, b;
            {
              scoped_lock lock(a, b);
            }
            unique_lock x(a, defer_lock), y(b, defer_lock);
            std::lock(x, y);
            return x.owns_lock() && y.owns_lock();
          }),
    CHECK(thread.promise,
          []() -> bool {
            promise<int> p;
            auto f = p.get_future().share();
            auto g = f;
            p.set_value(42);
            return f.get() == 42 && g.get() == 42;
          }),
    CHECK(thread.packaged_task,
          []() -> bool {
            packaged_task<int(int)> task([](int n) { return n * n; });
            auto f = task.get_future();
            thread t(std::move(task), 7);
            t.join();
            return f.get() == 49;
          }),
    CHECK(thread.future_exception,
          []() -> bool {
            promise<int> p;
            auto f = p.get_future();
            p.set_exception(make_exception_ptr(42));
            try {
              (void)f.get();
            } catch (int value) {
              return value == 42;
            }
            return false;
          }),
    CHECK(thread.release_acquire,
          []() -> bool {
            atomic<bool> ready{false};
            int data = 0;
            thread t([&] {
              data = 42;
              ready.store(true, memory_order_release);
            });
            while (!ready.load(memory_order_acquire))
              this_thread::yield();
            int observed = data;
            t.join();
            return observed == 42;
          }),
