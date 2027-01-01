// C++20 ranges algorithms whose middle-iterator argument prevents automatic
// substitution of a range for the (first,last) arguments in matrix.inc.
#define RANGE_CHECK(label, ...) ALG_ENTRY("std.ranges." #label, [[maybe_unused]] Row a{1,2,3,4}, r{}; [[maybe_unused]] int *b=a.data(), *e=b+4; __VA_ARGS__)
RANGE_CHECK(iterator.rotate.int.middle, std::ranges::rotate(b,b+1,e);return a==Row{2,3,4,1};)
RANGE_CHECK(range.rotate.int.middle, std::ranges::rotate(a,a.begin()+1);return a==Row{2,3,4,1};)
RANGE_CHECK(iterator.rotate_copy.int.middle, std::ranges::rotate_copy(b,b+1,e,r.begin());return r==Row{2,3,4,1};)
RANGE_CHECK(range.rotate_copy.int.middle, std::ranges::rotate_copy(a,a.begin()+1,r.begin());return r==Row{2,3,4,1};)
RANGE_CHECK(iterator.partial_sort.int.prefix, a={4,2,3,1};std::ranges::partial_sort(b,b+2,e);return a[0]==1&&a[1]==2;)
RANGE_CHECK(range.partial_sort.int.prefix, a={4,2,3,1};std::ranges::partial_sort(a,a.begin()+2);return a[0]==1&&a[1]==2;)
RANGE_CHECK(iterator.nth_element.int.middle, a={4,2,3,1};std::ranges::nth_element(b,b+1,e);return a[1]==2;)
RANGE_CHECK(range.nth_element.int.middle, a={4,2,3,1};std::ranges::nth_element(a,a.begin()+1);return a[1]==2;)
RANGE_CHECK(iterator.inplace_merge.int.interleave, a={1,3,2,4};std::ranges::inplace_merge(b,b+2,e);return a==Row{1,2,3,4};)
RANGE_CHECK(range.inplace_merge.int.interleave, a={1,3,2,4};std::ranges::inplace_merge(a,a.begin()+2);return a==Row{1,2,3,4};)
RANGE_CHECK(iterator.for_each_n.int.prefix, std::ranges::for_each_n(b,2,inc);return a==Row{2,3,3,4};)
RANGE_CHECK(iterator.copy_n.int.prefix, std::ranges::copy_n(b,2,r.begin());return r==Row{1,2,0,0};)
RANGE_CHECK(iterator.fill_n.int.prefix, std::ranges::fill_n(b,2,9);return a==Row{9,9,3,4};)
RANGE_CHECK(iterator.generate_n.int.prefix, std::ranges::generate_n(b,2,nine);return a==Row{9,9,3,4};)
RANGE_CHECK(range.min.int.all, return std::ranges::min(a)==1;)
RANGE_CHECK(range.max.int.all, return std::ranges::max(a)==4;)
RANGE_CHECK(range.minmax.int.all, auto v=std::ranges::minmax(a);return v.min==1&&v.max==4;)
RANGE_CHECK(range.find.int.projection, return std::ranges::find(a,6,twice)==a.begin()+2;)
RANGE_CHECK(range.sort.int.projection, std::ranges::sort(a,{},std::negate<int>{});return a==Row{4,3,2,1};)
RANGE_CHECK(iterator.find.int.counted, auto i=std::ranges::find(std::counted_iterator(b,4),std::default_sentinel,3);return i.count()==2;)
RANGE_CHECK(subrange.int.advance, auto s=std::ranges::subrange(b,e);s.advance(2);return s.size()==2&&*s.begin()==3;)
RANGE_CHECK(subrange.int.next, auto s=std::ranges::subrange(b,e);return s.next().front()==2;)
RANGE_CHECK(subrange.int.prev, auto s=std::ranges::subrange(b+1,e);return s.prev().front()==1;)
RANGE_CHECK(subrange.int.get, auto s=std::ranges::subrange(b,e);return std::ranges::get<1>(s)==e;)
RANGE_CHECK(subrange.int.empty, return std::ranges::subrange(b,b).empty();)
RANGE_CHECK(subrange.int.index, return std::ranges::subrange(b,e)[2]==3;)
RANGE_CHECK(subrange.int.back, return std::ranges::subrange(b,e).back()==4;)
RANGE_CHECK(subrange.int.data, return std::ranges::subrange(b,e).data()==b;)
RANGE_CHECK(advance.int.forward, auto i=b;std::ranges::advance(i,2);return *i==3;)
RANGE_CHECK(advance.int.to_end, auto i=b;std::ranges::advance(i,e);return i==e;)
RANGE_CHECK(advance.int.bound, auto i=b;return std::ranges::advance(i,6,e)==2&&i==e;)
RANGE_CHECK(distance.int.iterator, return std::ranges::distance(b,e)==4;)
RANGE_CHECK(distance.int.range, return std::ranges::distance(a)==4;)
RANGE_CHECK(next.int.one, return std::ranges::next(b)==b+1;)
RANGE_CHECK(next.int.many, return std::ranges::next(b,2)==b+2;)
RANGE_CHECK(next.int.sentinel, return std::ranges::next(b,e)==e;)
RANGE_CHECK(next.int.bounded, return std::ranges::next(b,6,e)==e;)
RANGE_CHECK(prev.int.one, return std::ranges::prev(e)==e-1;)
RANGE_CHECK(prev.int.many, return std::ranges::prev(e,2)==b+2;)
RANGE_CHECK(prev.int.bounded, return std::ranges::prev(e,6,b)==b;)
RANGE_CHECK(iter_move.int.first, return std::ranges::iter_move(b)==1;)
RANGE_CHECK(iter_swap.int.ends, std::ranges::iter_swap(b,e-1);return a==Row{4,2,3,1};)
RANGE_CHECK(swap.int.array, std::ranges::swap(a,r);return r==Row{1,2,3,4};)
#undef RANGE_CHECK

// Both free functions and range access customization points.
#define ACCESS(ns, label, ...) ALG_ENTRY("std." #ns #label, Row a{1,2,3,4}; return (__VA_ARGS__);)
#define ACCESS_CHECKS(prefix, ns) \
 ACCESS(prefix, begin.int.array, *ns::begin(a)==1) \
 ACCESS(prefix, cbegin.int.array, *ns::cbegin(a)==1) \
 ACCESS(prefix, end.int.array, ns::end(a)==a.end()) \
 ACCESS(prefix, cend.int.array, ns::cend(a)==a.cend()) \
 ACCESS(prefix, rbegin.int.array, *ns::rbegin(a)==4) \
 ACCESS(prefix, crbegin.int.array, *ns::crbegin(a)==4) \
 ACCESS(prefix, rend.int.array, ns::rend(a)==a.rend()) \
 ACCESS(prefix, crend.int.array, ns::crend(a)==a.crend()) \
 ACCESS(prefix, size.int.array, ns::size(a)==4) \
 ACCESS(prefix, ssize.int.array, ns::ssize(a)==4) \
 ACCESS(prefix, empty.int.array, !ns::empty(a)) \
 ACCESS(prefix, data.int.array, ns::data(a)==a.data())
ACCESS_CHECKS(iterator.,std)
ACCESS_CHECKS(ranges.,std::ranges)
ACCESS(ranges.,cdata.int.array,std::ranges::cdata(a)==a.data())
#undef ACCESS_CHECKS
#undef ACCESS

#define ITER_CHECK(label, ...) ALG_ENTRY("std.iterator." #label, [[maybe_unused]] Row a{1,2,3,4}; [[maybe_unused]] int *b=a.data(), *e=b+4; __VA_ARGS__)
ITER_CHECK(advance.int.pointer, auto i=b;std::advance(i,3);return *i==4;)
ITER_CHECK(distance.int.reverse, return std::distance(e,b)==-4;)
ITER_CHECK(next.int.pointer, return std::next(b,3)==e-1;)
ITER_CHECK(prev.int.pointer, return std::prev(e,2)==b+2;)
ITER_CHECK(iter_swap.int.ends, std::iter_swap(b,e-1);return a==Row{4,2,3,1};)
ITER_CHECK(swap.int.pair, std::swap(a[0],a[3]);return a==Row{4,2,3,1};)
ITER_CHECK(make_reverse_iterator.int.first, return *std::make_reverse_iterator(e)==4;)
ITER_CHECK(reverse_iterator.int.base, return std::reverse_iterator(e).base()==e;)
ITER_CHECK(reverse_iterator.int.postincrement, auto i=std::reverse_iterator(e);return *i++==4&&*i==3;)
ITER_CHECK(reverse_iterator.int.index, return std::reverse_iterator(e)[3]==1;)
ITER_CHECK(reverse_iterator.int.difference, return std::reverse_iterator(b)-std::reverse_iterator(e)==4;)
ITER_CHECK(make_move_iterator.int.first, return *std::make_move_iterator(b)==1;)
ITER_CHECK(move_iterator.int.index, return std::move_iterator(b)[2]==3;)
ITER_CHECK(move_iterator.int.base, return std::move_iterator(b).base()==b;)
ITER_CHECK(move_sentinel.int.distance, return std::move_sentinel(e)-std::move_iterator(b)==4;)
ITER_CHECK(counted_iterator.int.count, std::counted_iterator i(b,4);++i;return i.count()==3;)
ITER_CHECK(counted_iterator.int.base, std::counted_iterator i(b,4);return (i+2).base()==b+2;)
ITER_CHECK(counted_iterator.int.sentinel, std::counted_iterator i(b,4);return i+4==std::default_sentinel;)
ITER_CHECK(common_iterator.int.sentinel, using I=std::common_iterator<std::counted_iterator<int*>,std::default_sentinel_t>;I i{std::counted_iterator(b,4)},last{std::default_sentinel};return last-i==4;)
ITER_CHECK(unreachable_sentinel.int.pointer, return b!=std::unreachable_sentinel;)
ITER_CHECK(back_inserter.int.append, std::list<int> l{1};*std::back_inserter(l)=2;return l.back()==2;)
ITER_CHECK(front_inserter.int.prepend, std::list<int> l{1};*std::front_inserter(l)=2;return l.front()==2;)
ITER_CHECK(inserter.int.middle, std::list<int> l{1,3};*std::inserter(l,std::next(l.begin()))=2;return l==std::list{1,2,3};)
ITER_CHECK(istream_iterator.int.increment, std::istringstream s("1 42");std::istream_iterator<int> i(s);return *++i==42;)
ITER_CHECK(ostream_iterator.int.delimiter, std::ostringstream s;*std::ostream_iterator<int>(s,"!")=42;return s.str()=="42!";)
ITER_CHECK(istreambuf_iterator.char.first, std::istringstream s("abc");return *std::istreambuf_iterator<char>(s)=='a';)
ITER_CHECK(ostreambuf_iterator.char.write, std::ostringstream s;std::ostreambuf_iterator<char> i(s);*i='b';return !i.failed()&&s.str()=="b";)
#undef ITER_CHECK

#define VIEW(label, ...) ALG_ENTRY("std.views." #label, [[maybe_unused]] Row a{1,2,3,4}; __VA_ARGS__)
VIEW(empty.int.size, return std::views::empty<int>.empty();)
VIEW(single.int.value, return std::views::single(9).front()==9;)
VIEW(iota.int.bounded, return std::ranges::equal(std::views::iota(1,5),a);)
VIEW(iota.int.unbounded, return std::ranges::equal(std::views::iota(1)|std::views::take(4),a);)
VIEW(istream.int.extract, std::istringstream s("1 2 3 4");return std::ranges::equal(std::views::istream<int>(s),a);)
VIEW(all.int.reference, auto v=std::views::all(a);a[0]=8;return v.front()==8;)
VIEW(ref_view.int.base, std::ranges::ref_view v(a);return &v.base()==&a;)
VIEW(owning_view.int.temporary, auto v=std::views::all(Row{1,2,3,4});return v.base()==a;)
VIEW(filter.int.even, return std::ranges::equal(a|std::views::filter(even),std::array{2,4});)
VIEW(transform.int.twice, return std::ranges::equal(a|std::views::transform(twice),Row{2,4,6,8});)
VIEW(take.int.prefix, return std::ranges::equal(a|std::views::take(2),std::array{1,2});)
VIEW(take_while.int.prefix, return std::ranges::equal(a|std::views::take_while([](int x){return x<3;}),std::array{1,2});)
VIEW(drop.int.suffix, return std::ranges::equal(a|std::views::drop(2),std::array{3,4});)
VIEW(drop_while.int.suffix, return std::ranges::equal(a|std::views::drop_while([](int x){return x<3;}),std::array{3,4});)
VIEW(join.int.flatten, int v[][2]={{1,2},{3,4}};return std::ranges::equal(v|std::views::join,a);)
VIEW(split.int.element, auto v=a|std::views::split(3);return std::ranges::equal(*v.begin(),std::array{1,2});)
VIEW(split.int.pattern, std::array pattern{3,4};auto v=a|std::views::split(pattern);return std::ranges::equal(*v.begin(),std::array{1,2});)
VIEW(lazy_split.int.element, auto v=a|std::views::lazy_split(3);return std::ranges::equal(*v.begin(),std::array{1,2});)
VIEW(counted.int.pointer, return std::ranges::equal(std::views::counted(a.data(),4),a);)
VIEW(common.int.sentinel, auto s=std::ranges::subrange(std::counted_iterator(a.data(),4),std::default_sentinel);auto c=std::views::common(s);return c.end()-c.begin()==4;)
VIEW(reverse.int.order, return std::ranges::equal(a|std::views::reverse,Row{4,3,2,1});)
VIEW(elements.int.second, std::pair<int,int> p[]={{1,2},{3,4}};return std::ranges::equal(p|std::views::elements<1>,std::array{2,4});)
VIEW(keys.int.first, std::pair<int,int> p[]={{1,2},{3,4}};return std::ranges::equal(p|std::views::keys,std::array{1,3});)
VIEW(values.int.second, std::pair<int,int> p[]={{1,2},{3,4}};return std::ranges::equal(p|std::views::values,std::array{2,4});)
#undef VIEW

// Adaptor arithmetic and access. Use separate objects for each operation,
// particularly mutating postfix operations and reverse iterator offsets.
#define ADAPT(type, make, expected, op, ...) \
  ALG_ENTRY("std.iterator." #type ".int." #op, \
            int data[]{1,2,3,4};auto i=make;constexpr int first=expected; \
            __VA_ARGS__)
#define ADAPT_MATRIX(type, make, expected) \
 ADAPT(type,make,expected,dereference,return *i==first;) \
 ADAPT(type,make,expected,increment,return *++i==(first==1?2:3);) \
 ADAPT(type,make,expected,predecrement,++i;return *--i==first;) \
 ADAPT(type,make,expected,postdecrement,++i;auto j=i--;return *i==first&&*j!=first;) \
 ADAPT(type,make,expected,offset_plus,return *(i+3)==5-first;) \
 ADAPT(type,make,expected,offset_left,return *(3+i)==5-first;) \
 ADAPT(type,make,expected,offset_minus,auto j=i+3;return *(j-3)==first;) \
 ADAPT(type,make,expected,add_assign,i+=3;return *i==5-first;) \
 ADAPT(type,make,expected,subtract_assign,i+=3;i-=3;return *i==first;) \
 ADAPT(type,make,expected,equal,auto j=i;return i==j&&*j==first;) \
 ADAPT(type,make,expected,order,return (i<=>(i+2))<0&&*i==first;) \
 ADAPT(type,make,expected,iter_move,return std::ranges::iter_move(i)==first;) \
 ADAPT(type,make,expected,iter_swap,std::ranges::iter_swap(i,i+3);return *i==5-first;)
ADAPT_MATRIX(reverse_iterator,std::reverse_iterator(data+4),4)
ADAPT_MATRIX(move_iterator,std::move_iterator(data+0),1)
ADAPT_MATRIX(counted_iterator,std::counted_iterator(data+0,4),1)
#undef ADAPT_MATRIX
#undef ADAPT

#define ITERATOR_OP(label, ...) ALG_ENTRY("std.iterator." #label, int a[]{1,2,3,4}; __VA_ARGS__)
ITERATOR_OP(move_iterator.int.difference,return std::move_iterator(a+4)-std::move_iterator(a+0)==4;)
ITERATOR_OP(move_iterator.int.postincrement,auto i=std::move_iterator(a+0);return *i++==1&&*i==2;)
ITERATOR_OP(move_sentinel.int.base,return std::move_sentinel(a+4).base()==a+4;)
ITERATOR_OP(move_sentinel.int.equal,return std::move_iterator(a+4)==std::move_sentinel(a+4);)
ITERATOR_OP(counted_iterator.int.difference,auto i=std::counted_iterator(a+0,4);return i+2-i==2;)
ITERATOR_OP(counted_iterator.int.index,auto i=std::counted_iterator(a+0,4);return i[3]==4;)
ITERATOR_OP(counted_iterator.int.postincrement,auto i=std::counted_iterator(a+0,4);return *i++==1&&i.count()==3;)
ITERATOR_OP(counted_iterator.int.sentinel_distance,auto i=std::counted_iterator(a+0,4);return std::default_sentinel-i==4;)
ITERATOR_OP(next.int.list,std::list<int> l(a,a+4);return *std::next(l.begin())==2;)
ITERATOR_OP(prev.int.list,std::list<int> l(a,a+4);return *std::prev(l.end())==4;)
ITERATOR_OP(advance.int.list_backward,std::list<int> l(a,a+4);auto i=l.end();std::advance(i,-2);return *i==3;)
ITERATOR_OP(distance.int.list,std::list<int> l(a,a+4);return std::distance(l.begin(),l.end())==4;)
ITERATOR_OP(begin.int.builtin_array,return std::begin(a)==a;)
ITERATOR_OP(end.int.builtin_array,return std::end(a)==a+4;)
ITERATOR_OP(rbegin.int.builtin_array,return *std::rbegin(a)==4;)
ITERATOR_OP(rend.int.builtin_array,return std::rend(a).base()==a;)
ITERATOR_OP(size.int.builtin_array,return std::size(a)==4;)
ITERATOR_OP(ssize.int.builtin_array,return std::ssize(a)==4;)
ITERATOR_OP(empty.int.builtin_array,return !std::empty(a);)
ITERATOR_OP(data.int.builtin_array,return std::data(a)==a;)
#undef ITERATOR_OP
