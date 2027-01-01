template<class C> auto value(int key)->typename C::value_type {
 if constexpr (requires {typename C::mapped_type;}) return {key,key*10};
 else return key;
}
template<class C> C bank(int key=1) { return C{value<C>(key)}; }
template<class C,bool multi> auto associative() {
 using V=typename C::value_type;
 using A=typename C::allocator_type;
 static constexpr Test tests[]={
 CR(ctor.default_empty,C().empty())
 CR(ctor.allocator,C(A{}).empty())
 CT(ctor.range,V a[]{value<C>(1),value<C>(2)};C b(a,a+2);return b.size()==2;)
 CT(ctor.copy,C a=bank<C>();C b(a);a.clear();return b==bank<C>();)
 CT(ctor.copy_allocator,C a=bank<C>();return C(a,A{})==a;)
 CT(ctor.move,C a=bank<C>();C b(std::move(a));return b==bank<C>();)
 CT(ctor.move_allocator,C a=bank<C>();C b(std::move(a),A{});return b==bank<C>();)
 CR(ctor.initializer_list,C({value<C>(1),value<C>(1)}).size()==(multi?2:1))
 CT(assign.copy,C a,b=bank<C>();a=b;return a==b;)
 CT(assign.move,C a,b=bank<C>();a=std::move(b);return a==bank<C>();)
 CT(assign.initializer_list,C a;a={value<C>(1)};return a==bank<C>();)
 CR(get_allocator.default,C().get_allocator()==A{})
 CT(begin.mutable,C a=bank<C>();return *a.begin()==value<C>(1);)
 CT(begin.const,const C a=bank<C>();return *a.begin()==value<C>(1);)
 CT(end.empty,C a;return a.begin()==a.end();)
 CT(end.const,const C a=bank<C>();return next(a.begin())==a.end();)
 CT(cbegin.first,C a=bank<C>();return *a.cbegin()==value<C>(1);)
 CT(cend.last,C a=bank<C>();return next(a.cbegin())==a.cend();)
 CR(size.one,bank<C>().size()==1)
 CR(max_size.positive,C().max_size()>=2)
 CR(empty.nonempty,!bank<C>().empty())
 CT(clear.nonempty,C a=bank<C>();a.clear();return a.empty();)
 CT(insert.copy,C a;const V v=value<C>(1);a.insert(v);return a==bank<C>();)
 CT(insert.move,C a;a.insert(value<C>(1));return a==bank<C>();)
 CT(insert.duplicate,C a=bank<C>();a.insert(value<C>(1));return a.size()==(multi?2:1);)
 CT(insert.hint_copy,C a;const V v=value<C>(1);return *a.insert(a.end(),v)==v;)
 CT(insert.hint_move,C a;return *a.insert(a.end(),value<C>(1))==value<C>(1);)
 CT(insert.range,C a;V v[]{value<C>(1),value<C>(2)};a.insert(v,v+2);return a.size()==2;)
 CT(insert.initializer_list,C a;a.insert({value<C>(1)});return a==bank<C>();)
 CT(insert.node,C a=bank<C>(),b;b.insert(a.extract(1));return b==bank<C>();)
 CT(insert.hint_node,C a=bank<C>(),b;return *b.insert(b.end(),a.extract(1))==value<C>(1);)
 CT(emplace.present,C a=bank<C>();a.emplace(value<C>(1));return a.size()==(multi?2:1);)
 CT(emplace.missing,C a;a.emplace(value<C>(1));return a==bank<C>();)
 CT(emplace_hint.end,C a;return *a.emplace_hint(a.end(),value<C>(1))==value<C>(1);)
 CT(erase.iterator,C a=bank<C>();auto p=a.erase(a.begin());return a.empty()&&p==a.end();)
 CT(erase.const_iterator,C a=bank<C>();a.erase(a.cbegin());return a.empty();)
 CT(erase.range,C a=bank<C>();a.erase(a.begin(),a.end());return a.empty();)
 CT(erase.key,C a=bank<C>();return a.erase(1)==1&&a.empty();)
 CT(erase.missing,C a=bank<C>();return a.erase(2)==0&&a.size()==1;)
 CT(erase_if.match,C a=bank<C>();return std::erase_if(a,[](const V& v){return v==value<C>(1);})==1&&a.empty();)
 CT(swap.member,C a=bank<C>(),b;a.swap(b);return a.empty()&&b==bank<C>();)
 CT(swap.free,C a=bank<C>(),b;std::swap(a,b);return a.empty()&&b==bank<C>();)
 CT(extract.key,C a=bank<C>();auto n=a.extract(1);return !n.empty()&&a.empty();)
 CT(extract.position,C a=bank<C>();auto n=a.extract(a.begin());return bool(n)&&a.empty();)
 CT(extract.missing,C a=bank<C>();return a.extract(2).empty();)
 CT(node.allocator,C a=bank<C>();auto n=a.extract(1);return n.get_allocator()==A{};)
 CT(node.move_ctor,C a=bank<C>();auto x=a.extract(1);auto y=std::move(x);return x.empty()&&bool(y);)
 CT(node.move_assign,C a=bank<C>();auto x=a.extract(1);typename C::node_type y;y=std::move(x);return x.empty()&&bool(y);)
 CT(node.default_empty,typename C::node_type n;return n.empty()&&!n;)
 CT(node.swap_free,C a=bank<C>(),b=bank<C>(2);auto x=a.extract(1),y=b.extract(2);using std::swap;swap(x,y);a.insert(std::move(x));return a==bank<C>(2);)
 CT(node.swap,C a=bank<C>(),b=bank<C>(2);auto x=a.extract(1),y=b.extract(2);x.swap(y);a.insert(std::move(x));return a==bank<C>(2);)
 CT(merge.distinct,C a,b=bank<C>();a.merge(b);return a==bank<C>()&&b.empty();)
 CT(merge.move,C a;a.merge(bank<C>());return a==bank<C>();)
 CT(merge.duplicate,C a=bank<C>(),b=bank<C>();a.merge(b);return a.size()==(multi?2:1)&&b.size()==(multi?0:1);)
 CR(count.missing,bank<C>().count(2)==0)
 CR(count.present,bank<C>().count(1)==1)
 CT(find.mutable,C a=bank<C>();return a.find(1)==a.begin();)
 CT(find.const,const C a=bank<C>();return a.find(1)==a.begin();)
 CT(find.missing,C a=bank<C>();return a.find(2)==a.end();)
 CR(contains.present,bank<C>().contains(1))
 CR(contains.missing,!bank<C>().contains(2))
 CT(equal_range.mutable,C a=bank<C>();auto [l,r]=a.equal_range(1);return l==a.begin()&&r==a.end();)
 CT(equal_range.const,const C a=bank<C>();auto [l,r]=a.equal_range(1);return l==a.begin()&&r==a.end();)
 CT(equal_range.missing,C a=bank<C>();auto [l,r]=a.equal_range(2);return l==r;)
 CR(equal.same,bank<C>()==bank<C>())
 CR(not_equal.different,bank<C>()!=bank<C>(2))
 };
 RETURNS
}
template<class C> auto ordered() {
 using Compare=typename C::key_compare;
 static constexpr Test tests[]={
 CR(ctor.compare,C(Compare{}).empty())
 CR(ctor.compare_allocator,C(Compare{},typename C::allocator_type{}).empty())
 CT(ctor.range_compare_allocator,auto v=value<C>(1);return C(&v,&v+1,Compare{},typename C::allocator_type{})==bank<C>();)
 CR(ctor.list_compare_allocator,C({value<C>(1)},Compare{},typename C::allocator_type{})==bank<C>())
 CT(ctor.range_alloc,auto v=value<C>(1);C a(&v,&v+1,typename C::allocator_type{});return a==bank<C>();)
 CR(ctor.list_alloc,C({value<C>(1)},typename C::allocator_type{})==bank<C>())
 CT(rbegin.mutable,C a=bank<C>();return *a.rbegin()==value<C>(1);)
 CT(rbegin.const,const C a=bank<C>();return *a.rbegin()==value<C>(1);)
 CT(rend.mutable,C a=bank<C>();return next(a.rbegin())==a.rend();)
 CT(rend.const,const C a=bank<C>();return next(a.rbegin())==a.rend();)
 CT(crbegin.last,C a=bank<C>();return *a.crbegin()==value<C>(1);)
 CT(crend.first,C a=bank<C>();return next(a.crbegin())==a.crend();)
 CR(key_comp.ascending,C().key_comp()(1,2))
 CR(value_comp.ascending,C().value_comp()(value<C>(1),value<C>(2)))
 CT(lower_bound.mutable,C a=bank<C>();return a.lower_bound(1)==a.begin();)
 CT(lower_bound.const,const C a=bank<C>();return a.lower_bound(2)==a.end();)
 CT(upper_bound.mutable,C a=bank<C>();return a.upper_bound(1)==a.end();)
 CT(upper_bound.const,const C a=bank<C>();return a.upper_bound(0)==a.begin();)
 CR(less.before,bank<C>()<bank<C>(2))
 CR(greater.after,bank<C>(2)>bank<C>())
 CR(less_equal.same,bank<C>()<=bank<C>())
 CR(greater_equal.same,bank<C>()>=bank<C>())
 CR(spaceship.before,(bank<C>()<=>bank<C>(2))<0)
 };
 RETURNS
}
template<class C> auto hashed() {
 using H=typename C::hasher;
 using A=typename C::allocator_type;
 static constexpr Test tests[]={
 CR(ctor.bucket_hash_equal_allocator,C(8,H{},typename C::key_equal{},A{}).bucket_count()>=8)
 CT(ctor.range_hash_equal_allocator,auto v=value<C>(1);return C(&v,&v+1,8,H{},typename C::key_equal{},A{})==bank<C>();)
 CR(ctor.list_hash_equal_allocator,C({value<C>(1)},8,H{},typename C::key_equal{},A{})==bank<C>())
 CR(ctor.bucket_count,C(8).bucket_count()>=8)
 CR(ctor.bucket_allocator,C(8,A{}).bucket_count()>=8)
 CR(ctor.hash_allocator,C(8,H{},A{}).bucket_count()>=8)
 CT(ctor.range_allocator,auto v=value<C>(1);return C(&v,&v+1,8,A{})==bank<C>();)
 CT(ctor.range_hash_allocator,auto v=value<C>(1);return C(&v,&v+1,8,H{},A{})==bank<C>();)
 CR(ctor.list_allocator,C({value<C>(1)},8,A{})==bank<C>())
 CR(ctor.list_hash_allocator,C({value<C>(1)},8,H{},A{})==bank<C>())
 CT(bucket_count.nonempty,C a=bank<C>();return a.bucket_count()>0;)
 CT(max_bucket_count.bound,C a=bank<C>();return a.max_bucket_count()>=a.bucket_count();)
 CT(bucket_size.singleton,C a=bank<C>();return a.bucket_size(a.bucket(1))==1;)
 CT(bucket.valid,C a=bank<C>();return a.bucket(1)<a.bucket_count();)
 CT(begin.bucket,C a=bank<C>();return *a.begin(a.bucket(1))==value<C>(1);)
 CT(begin.const_bucket,const C a=bank<C>();return *a.begin(a.bucket(1))==value<C>(1);)
 CT(end.bucket,C a=bank<C>();auto n=a.bucket(1);return next(a.begin(n))==a.end(n);)
 CT(end.const_bucket,const C a=bank<C>();auto n=a.bucket(1);return next(a.begin(n))==a.end(n);)
 CT(cbegin.bucket,C a=bank<C>();return *a.cbegin(a.bucket(1))==value<C>(1);)
 CT(cend.bucket,C a=bank<C>();auto n=a.bucket(1);return next(a.cbegin(n))==a.cend(n);)
 CT(load_factor.singleton,C a=bank<C>();return a.load_factor()==1.0f/float(a.bucket_count());)
 CR(max_load_factor.default_value,C().max_load_factor()==1.0f)
 CT(max_load_factor.set,C a;a.max_load_factor(2);return a.max_load_factor()==2;)
 CT(rehash.grow,C a=bank<C>();a.rehash(127);return a.bucket_count()>=127&&a.contains(1);)
 CT(reserve.grow,C a=bank<C>();a.reserve(127);return a.bucket_count()>=127&&a.contains(1);)
 CR(hash_function.same,C().hash_function()(5)==H{}(5))
 CR(key_eq.same,C().key_eq()(1,1))
 };
 RETURNS
}
template<class C> auto unique_map() {
 static constexpr Test tests[]={
 CT(at.mutable,C a=bank<C>();a.at(1)=7;return a.find(1)->second==7;)
 CT(at.const,const C a=bank<C>();return a.at(1)==10;)
 CT(at.const_missing,const C a;return throws<out_of_range>([&]{(void)a.at(1);});)
 CT(at.missing,C a;return throws<out_of_range>([&]{(void)a.at(1);});)
 CT(subscript.copy,C a;const int k=1;return a[k]==0&&a.size()==1;)
 CT(subscript.move,C a=bank<C>();return a[1]==10;)
 CT(try_emplace.copy,C a;const int k=1;return a.try_emplace(k,7).second&&a.at(1)==7;)
 CT(try_emplace.move,C a;return a.try_emplace(1,7).second&&a.at(1)==7;)
 CT(try_emplace.duplicate,C a=bank<C>();return !a.try_emplace(1,7).second&&a.at(1)==10;)
 CT(try_emplace.hint_copy,C a;const int k=1;return a.try_emplace(a.end(),k,7)->second==7;)
 CT(try_emplace.hint_move,C a;return a.try_emplace(a.end(),1,7)->second==7;)
 CT(insert_or_assign.copy,C a;const int k=1;return a.insert_or_assign(k,7).second&&a.at(1)==7;)
 CT(insert_or_assign.move,C a=bank<C>();return !a.insert_or_assign(1,7).second&&a.at(1)==7;)
 CT(insert_or_assign.hint_copy,C a;const int k=1;return a.insert_or_assign(a.end(),k,7)->second==7;)
 CT(insert_or_assign.hint_move,C a;return a.insert_or_assign(a.end(),1,7)->second==7;)
 };
 RETURNS
}
template<class C> auto map_nodes() {
 static constexpr Test tests[]={
 CT(node.key,C a=bank<C>();auto n=a.extract(1);n.key()=2;a.insert(std::move(n));return a.contains(2);)
 CT(node.mapped,C a=bank<C>();auto n=a.extract(1);n.mapped()=42;a.insert(std::move(n));return a.find(1)->second==42;)
 CT(insert.convertible,C a;a.insert(pair{1,10});return a==bank<C>();)
 CT(insert.hint_convertible,C a;a.insert(a.end(),pair{1,10});return a==bank<C>();)
 };
 RETURNS
}
template<class C> auto set_nodes() {
 static constexpr Test tests[]={
 CT(node.value,C a=bank<C>();auto n=a.extract(1);n.value()=2;a.insert(std::move(n));return a.contains(2);)
 };
 RETURNS
}

// The probe cannot be converted to the key type, so these calls require
// transparent lookup and cannot silently select the key_type overload.
struct Probe {
 int key;
 friend bool operator==(Probe p,int key){return p.key==key;}
 friend bool operator<(Probe p,int key){return p.key<key;}
 friend bool operator<(int key,Probe p){return key<p.key;}
};
struct ProbeHash {
 using is_transparent=void;
 size_t operator()(int x) const {return hash<int>{}(x);}
 size_t operator()(Probe p) const {return (*this)(p.key);}
};
template<class C> auto transparent_lookup(){
 static constexpr Test tests[]={
 CT(find.transparent,C a=bank<C>();return a.find(Probe{1})==a.begin();)
 CT(find.transparent_const,const C a=bank<C>();return a.find(Probe{1})==a.begin();)
 CT(find.transparent_miss,C a=bank<C>();return a.find(Probe{2})==a.end();)
 CR(count.transparent,bank<C>().count(Probe{1})==1)
 CR(count.transparent_miss,bank<C>().count(Probe{2})==0)
 CR(contains.transparent,bank<C>().contains(Probe{1}))
 CR(contains.transparent_miss,!bank<C>().contains(Probe{2}))
 CT(equal_range.transparent,C a=bank<C>();auto [l,h]=a.equal_range(Probe{1});return l==a.begin()&&h==a.end();)
 CT(equal_range.transparent_const,const C a=bank<C>();auto [l,h]=a.equal_range(Probe{1});return l==a.begin()&&h==a.end();)
 };
 RETURNS
}
template<class C> auto transparent_bounds(){
 static constexpr Test tests[]={
 CT(lower_bound.transparent,C a=bank<C>();return a.lower_bound(Probe{1})==a.begin();)
 CT(lower_bound.transparent_const,const C a=bank<C>();return a.lower_bound(Probe{1})==a.begin();)
 CT(upper_bound.transparent,C a=bank<C>();return a.upper_bound(Probe{1})==a.end();)
 CT(upper_bound.transparent_const,const C a=bank<C>();return a.upper_bound(Probe{1})==a.end();)
 };
 RETURNS
}

// Cross-family merge has a separate overload for multi and unique sources.
// Require that equivalent nodes remain in the source of a unique destination.
template<class D,class S,bool multi> auto cross_merge(){
 static constexpr Test tests[]={
 CT(merge.other_family,D dst;S src=bank<S>();dst.merge(src);return dst==bank<D>()&&src.empty();)
 CT(merge.other_family_move,D dst;dst.merge(bank<S>());return dst==bank<D>();)
 CT(merge.other_family_collision,D dst=bank<D>();S src=bank<S>();dst.merge(src);return dst.count(1)==(multi?2:1)&&src.count(1)==(multi?0:1);)
 };
 RETURNS
}
template<class C> auto unique_nodes(){
 static constexpr Test tests[]={
 CT(insert.node_conflict,C a=bank<C>(),b=bank<C>();auto r=a.insert(b.extract(1));return !r.inserted&&r.position==a.begin()&&!r.node.empty();)
 CT(insert.node_empty,C a;auto r=a.insert(typename C::node_type{});return !r.inserted&&r.position==a.end()&&r.node.empty();)
 CT(insert.node_hint_conflict,C a=bank<C>(),b=bank<C>();auto n=b.extract(1);auto p=a.insert(a.end(),std::move(n));return p==a.begin()&&!n.empty();)
 };
 RETURNS
}
