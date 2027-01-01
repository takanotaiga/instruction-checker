// Common sequence requirements. Use 0 and 1 so vector<bool> follows the
// same sequence checks without relying on conversion of wider integers.
template<class C> auto seq() {
 using V=typename C::value_type;
 using A=typename C::allocator_type;
 static constexpr Test tests[]={
  CR(ctor.default_empty,C().empty())
  CR(ctor.allocator,C(A{}).empty())
  CR(ctor.count,C(2)==C({0,0}))
  CR(ctor.count_allocator,C(2,A{})==C({0,0}))
  CR(ctor.fill_allocator,C(2,V(1),A{})==C({1,1}))
  CR(ctor.list_allocator,C({0,1},A{})==C({0,1}))
  CT(ctor.range_allocator,V v[]{1,0};return C(v,v+2,A{})==C({1,0});)
  CR(ctor.fill,C(2,V(1))==C({1,1}))
  CT(ctor.range,V a[]{1,0};return C(a,a+2)==C({1,0});)
  CT(ctor.copy,C a{1,0};C b(a);a.clear();return b==C({1,0});)
  CT(ctor.copy_allocator,C a{1,0};return C(a,A())==a;)
  CT(ctor.move,C a{1,0};C b(std::move(a));return b==C({1,0});)
  CT(ctor.move_allocator,C a{1,0};C b(std::move(a),A{});return b==C({1,0});)
  CR(ctor.initializer_list,C({1,0}).front()==1)
  CT(assign.copy,C a,b{1,0};a=b;return a==b;)
  CT(assign.move,C a,b{1,0};a=std::move(b);return a==C({1,0});)
  CT(assign.list,C a;a={1,0};return a==C({1,0});)
  CT(assign.fill,C a;a.assign(2,V(1));return a==C({1,1});)
  CT(assign.range,V a[]{1,0};C b;b.assign(a,a+2);return b==C({1,0});)
  CT(assign.initializer_list,C a;a.assign({1,0});return a==C({1,0});)
  CR(get_allocator.default,C().get_allocator()==A())
  CT(begin.mutable,C a{0};*a.begin()=1;return a.front()==1;)
  CT(begin.const,const C a{1,0};return *a.begin()==1;)
  CT(end.empty,C a;return a.begin()==a.end();)
  CT(end.const,const C a{1};return next(a.begin())==a.end();)
  CT(cbegin.first,C a{1};return *a.cbegin()==1;)
  CT(cend.last,C a{1};return next(a.cbegin())==a.cend();)
  CR(empty.nonempty,!C({1}).empty())
  CR(max_size.positive,C().max_size()>=2)
  CT(front.mutable,C a{0};a.front()=1;return *a.begin()==1;)
  CT(front.const,const C a{1,0};return a.front()==1;)
  CT(clear.nonempty,C a{1};a.clear();return a.empty();)
  CT(resize.grow,C a{1};a.resize(3);return a==C({1,0,0});)
  CT(resize.fill,C a{0};a.resize(2,V(1));return a==C({0,1});)
  CT(resize.shrink,C a{1,0};a.resize(1);return a==C({1});)
  CT(swap.member,C a{1},b{0};a.swap(b);return a==C({0})&&b==C({1});)
  CT(swap.free,C a{1},b{0};std::swap(a,b);return a==C({0})&&b==C({1});)
  CT(erase.free,C a{0,1,0};return std::erase(a,V(0))==2&&a==C({1});)
  CT(erase_if.free,C a{0,1,0};return std::erase_if(a,[](V v){return v==0;})==2&&a==C({1});)
  CMP(C({0}),C({1}))
 };
 RETURNS
}
template<class C> auto back_seq() {
 using V=typename C::value_type;
 static constexpr Test tests[]={
 CT(rbegin.mutable,C a{0,1};return *a.rbegin()==1;)
 CT(rbegin.const,const C a{0,1};return *a.rbegin()==1;)
 CT(rend.mutable,C a{0};return next(a.rbegin())==a.rend();)
 CT(rend.const,const C a{0};return next(a.rbegin())==a.rend();)
 CT(crbegin.last,C a{0,1};return *a.crbegin()==1;)
 CT(crend.first,C a{0};return next(a.crbegin())==a.crend();)
 CR(size.nonempty,C({0,1}).size()==2)
 CT(back.mutable,C a{0};a.back()=1;return a.front()==1;)
 CT(back.const,const C a{0,1};return a.back()==1;)
 CT(push_back.copy,C a;const V v=1;a.push_back(v);return a==C({1});)
 CT(push_back.move,C a;a.push_back(V(1));return a==C({1});)
 CT(emplace_back.value,C a;a.emplace_back(1);return a==C({1});)
 CT(pop_back.last,C a{0,1};a.pop_back();return a==C({0});)
 CT(emplace.first,C a{0};a.emplace(a.begin(),1);return a==C({1,0});)
 CT(insert.copy,C a{0};const V v=1;a.insert(a.begin(),v);return a==C({1,0});)
 CT(insert.move,C a{0};a.insert(a.begin(),V(1));return a==C({1,0});)
 CT(insert.count,C a{0};a.insert(a.end(),2,V(1));return a==C({0,1,1});)
 CT(insert.range,C a{0};V v[]{1,0};a.insert(a.begin(),v,v+2);return a==C({1,0,0});)
 CT(insert.initializer_list,C a{0};a.insert(a.end(),{1,0});return a==C({0,1,0});)
 CT(erase.first,C a{0,1};auto p=a.erase(a.begin());return p==a.begin()&&a==C({1});)
 CT(erase.range,C a{0,1};auto p=a.erase(a.begin(),a.end());return p==a.end()&&a.empty();)
 };
 RETURNS
}
template<class C> auto random_seq(){
 static constexpr Test tests[]={
 CT(at.mutable,C a{0};a.at(0)=1;return a.front()==1;)
 CT(at.const,const C a{0,1};return a.at(1)==1;)
 CT(at.const_out_of_range,const C a;return throws<out_of_range>([&]{(void)a.at(0);});)
 CT(at.out_of_range,C a;return throws<out_of_range>([&]{(void)a.at(0);});)
 CT(subscript.mutable,C a{0};a[0]=1;return a.front()==1;)
 CT(subscript.const,const C a{0,1};return a[1]==1;)
 CT(shrink_to_fit.preserve,C a{0,1};a.shrink_to_fit();return a==C({0,1});)
 };
 RETURNS
}
template<class C> auto front_seq(){
 static constexpr Test tests[]={
 CT(push_front.copy,C a{2};const int v=1;a.push_front(v);return a==C({1,2});)
 CT(push_front.move,C a{2};a.push_front(1);return a==C({1,2});)
 CT(emplace_front.value,C a{2};return a.emplace_front(1)==1&&a==C({1,2});)
 CT(pop_front.first,C a{1,2};a.pop_front();return a==C({2});)
 };
 RETURNS
}
template<class C> auto linked_seq(){
 static constexpr Test tests[]={
 CT(merge.copy,C a{1,3},b{2};a.merge(b);return b.empty()&&a==C({1,2,3});)
 CT(merge.move,C a{1,3};a.merge(C{2});return a==C({1,2,3});)
 CT(merge.compare,C a{3,1},b{2};a.merge(b,greater<>{});return a==C({3,2,1});)
 CT(merge.move_compare,C a{3,1};a.merge(C{2},greater<>{});return a==C({3,2,1});)
 CT(remove.matching,C a{1,2,1};return a.remove(1)==2&&a==C({2});)
 CT(remove_if.matching,C a{1,2,1};return a.remove_if([](int x){return x%2;})==2&&a==C({2});)
 CT(unique.duplicates,C a{1,1,2};return a.unique()==1&&a==C({1,2});)
 CT(unique.predicate,C a{1,3,2};return a.unique([](int a,int b){return a%2==b%2;})==1&&a==C({1,2});)
 CT(sort.ascending,C a{2,1};a.sort();return a==C({1,2});)
 CT(sort.compare,C a{1,2};a.sort(greater<>{});return a==C({2,1});)
 CT(reverse.nonempty,C a{1,2};a.reverse();return a==C({2,1});)
 };
 RETURNS
}
inline constexpr Test list_tests[]={
 CT(splice.all,list a{3},b{1,2};a.splice(a.begin(),b);return a==list{1,2,3}&&b.empty();)
 CT(splice.all_move,list a{3};a.splice(a.begin(),list{1,2});return a==list{1,2,3};)
 CT(splice.one,list a{3},b{1,2};a.splice(a.begin(),b,b.begin());return a==list{1,3}&&b==list{2};)
 CT(splice.one_move,list a{3},b{1,2};a.splice(a.begin(),std::move(b),b.begin());return a==list{1,3};)
 CT(splice.range,list a{3},b{1,2};a.splice(a.begin(),b,b.begin(),b.end());return a==list{1,2,3};)
 CT(splice.range_move,list a{3},b{1,2};a.splice(a.begin(),std::move(b),b.begin(),b.end());return a==list{1,2,3};)
};
inline constexpr Test flist_tests[]={
 CT(before_begin.mutable,forward_list a{2};return next(a.before_begin())==a.begin();)
 CT(before_begin.const,const forward_list a{2};return next(a.before_begin())==a.begin();)
 CT(cbefore_begin.first,forward_list a{2};return next(a.cbefore_begin())==a.cbegin();)
 CT(insert_after.copy,forward_list a{2};const int v=1;a.insert_after(a.before_begin(),v);return a==forward_list{1,2};)
 CT(insert_after.move,forward_list a{2};a.insert_after(a.before_begin(),1);return a==forward_list{1,2};)
 CT(insert_after.fill,forward_list a{2};a.insert_after(a.before_begin(),2,1);return a==forward_list{1,1,2};)
 CT(insert_after.range,forward_list a{2};int v[]{0,1};a.insert_after(a.before_begin(),v,v+2);return a==forward_list{0,1,2};)
 CT(insert_after.initializer_list,forward_list a{2};a.insert_after(a.before_begin(),{0,1});return a==forward_list{0,1,2};)
 CT(emplace_after.first,forward_list a{2};a.emplace_after(a.before_begin(),1);return a==forward_list{1,2};)
 CT(erase_after.first,forward_list a{1,2};a.erase_after(a.before_begin());return a==forward_list{2};)
 CT(erase_after.range,forward_list a{1,2};a.erase_after(a.before_begin(),a.end());return a.empty();)
 CT(splice_after.all,forward_list a{3},b{1,2};a.splice_after(a.before_begin(),b);return a==forward_list{1,2,3}&&b.empty();)
 CT(splice_after.all_move,forward_list a{3};a.splice_after(a.before_begin(),forward_list{1,2});return a==forward_list{1,2,3};)
 CT(splice_after.one,forward_list a{3},b{1,2};a.splice_after(a.before_begin(),b,b.before_begin());return a==forward_list{1,3}&&b==forward_list{2};)
 CT(splice_after.one_move,forward_list a{3},b{1,2};a.splice_after(a.before_begin(),std::move(b),b.before_begin());return a==forward_list{1,3};)
 CT(splice_after.range,forward_list a{3},b{1,2};a.splice_after(a.before_begin(),b,b.before_begin(),b.end());return a==forward_list{1,2,3};)
 CT(splice_after.range_move,forward_list a{3},b{1,2};a.splice_after(a.before_begin(),std::move(b),b.before_begin(),b.end());return a==forward_list{1,2,3};)
};
template<class C> auto capacity_checks(){
 static constexpr Test tests[]={
 CT(reserve.grow,C a{1};a.reserve(256);return a.capacity()>=256&&a.front()==1;)
 CT(capacity.nonempty,C a{1,0};return a.capacity()>=a.size();)
 CT(reserve.no_shrink,C a;a.reserve(256);auto n=a.capacity();a.reserve(8);return a.capacity()==n;)
 };
 RETURNS
}
inline constexpr Test vector_tests[]={
 CT(data.mutable,vector a{1,2};a.data()[1]=3;return a.back()==3;)
 CT(data.const,const vector a{1,2};return a.data()==&a.front();)
};
inline constexpr Test bool_tests[]={
 CT(flip.all,vector<bool> a{true,false};a.flip();return a==vector<bool>{false,true};)
 CT(reference.flip,vector<bool> a{true};a[0].flip();return !a[0];)
 CT(reference.assign_bool,vector<bool> a{true};a[0]=false;return !a[0];)
 CT(reference.copy,vector<bool> a{true,false};a[1]=a[0];return a[1];)
 CT(reference.swap,vector<bool> a{true,false};vector<bool>::swap(a[0],a[1]);return a==vector<bool>{false,true};)
 CT(hash.same,vector<bool> a{true,false},b=a;return hash<vector<bool>>{}(a)==hash<vector<bool>>{}(b);)
};

using Arr=array<int,2>;
inline constexpr Test fixed_tests[]={
 CT(begin.mutable,Arr a{1,2};return *a.begin()==1;)
 CT(begin.const,const Arr a{1,2};return *a.begin()==1;)
 CT(end.mutable,Arr a{1,2};return a.end()==a.begin()+2;)
 CT(end.const,const Arr a{1,2};return a.end()==a.begin()+2;)
 CT(cbegin.first,Arr a{1,2};return *a.cbegin()==1;)
 CT(cend.last,Arr a{1,2};return a.cend()==a.cbegin()+2;)
 CT(rbegin.mutable,Arr a{1,2};return *a.rbegin()==2;)
 CT(rbegin.const,const Arr a{1,2};return *a.rbegin()==2;)
 CT(rend.mutable,Arr a{1,2};return a.rend()==a.rbegin()+2;)
 CT(rend.const,const Arr a{1,2};return a.rend()==a.rbegin()+2;)
 CT(crbegin.last,Arr a{1,2};return *a.crbegin()==2;)
 CT(crend.first,Arr a{1,2};return a.crend()==a.crbegin()+2;)
 CR(empty.zero,(array<int,0>{}.empty()))
 CR(size.fixed,Arr{}.size()==2)
 CR(max_size.fixed,Arr{}.max_size()==2)
 CT(front.mutable,Arr a{};a.front()=1;return a[0]==1;)
 CT(front.const,const Arr a{1,2};return a.front()==1;)
 CT(back.mutable,Arr a{};a.back()=1;return a[1]==1;)
 CT(back.const,const Arr a{1,2};return a.back()==2;)
 CT(at.mutable,Arr a{};a.at(1)=1;return a.back()==1;)
 CT(at.const,const Arr a{1,2};return a.at(1)==2;)
 CT(at.out_of_range,Arr a{};return throws<out_of_range>([&]{(void)a.at(2);});)
 CT(at.const_out_of_range,const Arr a{};return throws<out_of_range>([&]{(void)a.at(2);});)
 CT(subscript.mutable,Arr a{};a[1]=2;return a.back()==2;)
 CT(subscript.const,const Arr a{1,2};return a[1]==2;)
 CT(data.mutable,Arr a{};return a.data()==&a[0];)
 CT(data.const,const Arr a{};return a.data()==&a[0];)
 CT(fill.all,Arr a{};a.fill(7);return a==Arr{7,7};)
 CT(swap.member,Arr a{1,2},b{};a.swap(b);return b==Arr{1,2};)
 CT(swap.free,Arr a{1,2},b{};std::swap(a,b);return b==Arr{1,2};)
 CT(get.mutable,Arr a{};get<0>(a)=1;return a.front()==1;)
 CT(get.const,const Arr a{1,2};return get<1>(a)==2;)
 CR(get.move,get<1>(Arr{1,2})==2)
 CT(get.const_move,const Arr a{1,2};return get<1>(std::move(a))==2;)
 CR(tuple_size.fixed,tuple_size_v<Arr> ==2)
 CR(tuple_element.first,(is_same_v<tuple_element_t<0,Arr>,int>))
 CT(to_array.copy,int a[]{1,2};return to_array(a)==Arr{1,2};)
 CT(to_array.move,int a[]{1,2};return to_array(std::move(a))==Arr{1,2};)
 CMP((Arr{1,2}),(Arr{2,1}))
};
template<size_t Extent> auto spans(){
 using S=span<int,Extent>;
 static constexpr Test tests[]={
 CT(ctor.count,int a[]{1,2};return S(a,2).size()==2;)
 CT(ctor.sentinel,int a[]{1,2};return S(a,a+2).data()==a;)
 CT(ctor.c_array,int a[]{1,2};return S(a).back()==2;)
 CT(ctor.array,Arr a{1,2};return S(a).front()==1;)
 CT(ctor.const_array,const Arr a{1,2};return span<const int,Extent>(a).back()==2;)
 CT(ctor.range,vector a{1,2};return S(a).data()==a.data();)
 CT(ctor.span,int a[]{1,2};S s(a);return span<const int,Extent>(s).data()==a;)
 CT(ctor.copy,int a[]{1,2};S s(a);S t(s);return t.data()==a;)
 CT(assign.copy,int a[]{1,2},b[]{3,4};S s(a);s=S(b);return s.data()==b;)
 CT(begin.first,int a[]{1,2};return *S(a).begin()==1;)
 CT(end.last,int a[]{1,2};S s(a);return s.end()==s.begin()+2;)
 CT(rbegin.last,int a[]{1,2};return *S(a).rbegin()==2;)
 CT(rend.first,int a[]{1,2};S s(a);return s.rend()==s.rbegin()+2;)
 CT(front.first,int a[]{1,2};return S(a).front()==1;)
 CT(back.last,int a[]{1,2};return S(a).back()==2;)
 CT(subscript.write,int a[]{1,2};S s(a);s[1]=3;return a[1]==3;)
 CT(data.first,int a[]{1,2};return S(a).data()==a;)
 CT(size.elements,int a[]{1,2};return S(a).size()==2;)
 CT(size_bytes.bytes,int a[]{1,2};return S(a).size_bytes()==sizeof(a);)
 CT(empty.nonempty,int a[]{1,2};return !S(a).empty();)
 CT(first.static_count,int a[]{1,2};return S(a).template first<1>().back()==1;)
 CT(first.dynamic_count,int a[]{1,2};return S(a).first(1).back()==1;)
 CT(last.static_count,int a[]{1,2};return S(a).template last<1>().front()==2;)
 CT(last.dynamic_count,int a[]{1,2};return S(a).last(1).front()==2;)
 CT(subspan.static_count,int a[]{1,2};return S(a).template subspan<1,1>().front()==2;)
 CT(subspan.static_tail,int a[]{1,2};return S(a).template subspan<1>().size()==1;)
 CT(subspan.dynamic_tail,int a[]{1,2};return S(a).subspan(1).size()==1;)
 CT(subspan.empty_end,int a[]{1,2};return S(a).subspan(2).empty();)
 CT(subspan.dynamic_count,int a[]{1,2};return S(a).subspan(1,1).front()==2;)
 CT(as_bytes.size,int a[]{1,2};return as_bytes(S(a)).size()==sizeof a;)
 CT(as_writable_bytes.write,int a[]{1,2};auto b=as_writable_bytes(S(a));std::fill(b.begin(),b.end(),std::byte{});return a[0]==0&&a[1]==0;)
 };
 RETURNS
}
template<class C> auto adaptor(){
 using A=allocator<int>;
 using Q=typename C::container_type;
 static constexpr Test tests[]={
 CR(ctor.default_empty,C().empty())
 CR(ctor.allocator,C(A{}).empty())
 CT(ctor.copy_container,Q q{1,2};return C(q).size()==2;)
 CR(ctor.move_container,C(Q{1,2}).size()==2)
 CT(ctor.copy_container_alloc,Q q{1,2};return C(q,A{}).size()==2;)
 CR(ctor.move_container_alloc,C(Q{1,2},A{}).size()==2)
 CT(ctor.copy_alloc,C a(Q{1,2});return C(a,A{}).size()==2;)
 CT(ctor.move_alloc,C a(Q{1,2});return C(std::move(a),A{}).size()==2;)
 CT(ctor.copy,C a(Q{1,2});C b(a);a.pop();return b.size()==2;)
 CT(ctor.move,C a(Q{1,2});C b(std::move(a));return b.size()==2;)
 CT(assign.copy,C a(Q{1,2}),b;b=a;return a==b;)
 CT(assign.move,C a(Q{1,2}),b;b=std::move(a);return b.size()==2;)
 CR(size.nonempty,C(Q{1,2}).size()==2)
 CR(empty.nonempty,!C(Q{1,2}).empty())
 CT(push.copy,C a;const int x=1;a.push(x);return a.size()==1;)
 CT(push.move,C a;a.push(1);return a.size()==1;)
 CT(emplace.value,C a;a.emplace(1);return a.size()==1;)
 CT(pop.last,C a(Q{1});a.pop();return a.empty();)
 CT(swap.member,C a(Q{1}),b;a.swap(b);return a.empty()&&b.size()==1;)
 CT(swap.free,C a(Q{1}),b;std::swap(a,b);return a.empty()&&b.size()==1;)
 CMP(C(Q{1}),C(Q{2}))
 };
 RETURNS
}
inline constexpr Test stack_tests[]={
 CT(top.mutable,stack<int> a;a.push(1);a.push(2);return a.top()==2;)
 CT(top.const,const stack<int> a(deque{1,2});return a.top()==2;)
 CT(pop.lifo,stack<int> a(deque{1,2});a.pop();return a.top()==1;)
};
inline constexpr Test queue_tests[]={
 CT(front.mutable,queue<int> a(deque{1,2});return a.front()==1;)
 CT(front.const,const queue<int> a(deque{1,2});return a.front()==1;)
 CT(back.mutable,queue<int> a(deque{1,2});return a.back()==2;)
 CT(back.const,const queue<int> a(deque{1,2});return a.back()==2;)
 CT(pop.fifo,queue<int> a(deque{1,2});a.pop();return a.front()==2;)
};
using Heap=priority_queue<int>;
inline constexpr Test heap_tests[]={
 CR(ctor.default_empty,Heap().empty())
 CR(ctor.compare,Heap(less<int>{}).empty())
 CT(ctor.copy_container,vector v{1,2};return Heap(less<int>{},v).top()==2;)
 CR(ctor.move_container,Heap(less<int>{},vector{1,2}).top()==2)
 CT(ctor.range,int a[]{1,3,2};return Heap(a,a+3).top()==3;)
 CT(ctor.range_copy,int a[]{1,3,2};vector v{4};return Heap(a,a+3,less<int>{},v).top()==4;)
 CT(ctor.range_move,int a[]{1,3,2};return Heap(a,a+3,less<int>{},vector{4}).top()==4;)
 CR(ctor.alloc,Heap(allocator<int>{}).empty())
 CR(ctor.compare_alloc,Heap(less<int>{},allocator<int>{}).empty())
 CT(ctor.copy_container_alloc,vector v{1,2};return Heap(less<int>{},v,allocator<int>{}).top()==2;)
 CR(ctor.move_container_alloc,Heap(less<int>{},vector{1,2},allocator<int>{}).top()==2)
 CT(ctor.copy_alloc,Heap a;a.push(1);return Heap(a,allocator<int>{}).top()==1;)
 CT(ctor.move_alloc,Heap a;a.push(1);return Heap(std::move(a),allocator<int>{}).top()==1;)
 CT(ctor.copy,Heap a;a.push(3);Heap b(a);a.pop();return b.top()==3;)
 CT(ctor.move,Heap a;a.push(3);Heap b(std::move(a));return b.top()==3;)
 CT(assign.copy,Heap a,b;a.push(3);b=a;a.pop();return b.top()==3;)
 CT(assign.move,Heap a,b;a.push(3);b=std::move(a);return b.top()==3;)
 CT(top.maximum,Heap a;a.push(3);a.push(1);return a.top()==3;)
 CT(empty.nonempty,Heap a;a.push(1);return !a.empty();)
 CT(size.nonempty,Heap a;a.push(1);return a.size()==1;)
 CT(push.copy,Heap a;const int x=1;a.push(x);return a.top()==1;)
 CT(push.move,Heap a;a.push(1);return a.top()==1;)
 CT(emplace.value,Heap a;a.emplace(1);return a.top()==1;)
 CT(pop.maximum,Heap a;a.push(2);a.push(1);a.pop();return a.top()==1;)
 CT(swap.member,Heap a,b;a.push(1);a.swap(b);return b.top()==1;)
 CT(swap.free,Heap a,b;a.push(1);std::swap(a,b);return b.top()==1;)
};
inline constexpr Test span_empty[]={
 CR(ctor.default_empty,span<int>().empty())
};
