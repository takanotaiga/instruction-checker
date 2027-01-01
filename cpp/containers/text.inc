template<class T,class S> auto common_text(){
 using View=basic_string_view<T>;
 static constexpr T abc[]{'a','b','c',0},bc[]{'b','c',0},ab[]{'a','b',0};
 static constexpr Test tests[]={
 CR(ctor.default_empty,S().empty())
 CR(ctor.c_string,S(abc).size()==3)
 CR(ctor.pointer_count,S(abc,2)==ab)
 CR(ctor.iterator_pair,S(abc,abc+2)==ab)
 CT(ctor.copy,S a(abc);return S(a)==abc;)
 CT(assign.copy,S a(abc),b;b=a;return b==abc;)
 CT(begin.first,S a(abc);return *a.begin()=='a';)
 CT(end.last,S a(abc);return a.end()==a.begin()+3;)
 CT(cbegin.first,S a(abc);return *a.cbegin()=='a';)
 CT(cend.last,S a(abc);return a.cend()==a.cbegin()+3;)
 CT(rbegin.last,S a(abc);return *a.rbegin()=='c';)
 CT(rend.first,S a(abc);return a.rend()==a.rbegin()+3;)
 CT(crbegin.last,S a(abc);return *a.crbegin()=='c';)
 CT(crend.first,S a(abc);return a.crend()==a.crbegin()+3;)
 CR(size.nonempty,S(abc).size()==3)
 CR(length.nonempty,S(abc).length()==3)
 CR(max_size.positive,S(abc).max_size()>=3)
 CR(empty.nonempty,!S(abc).empty())
 CR(subscript.second,S(abc)[1]=='b')
 CR(at.second,S(abc).at(1)=='b')
 CR(at.invalid,throws<out_of_range>([]{(void)S(abc).at(3);}))
 CR(front.first,S(abc).front()=='a')
 CR(back.last,S(abc).back()=='c')
 CR(data.second,S(abc).data()[1]=='b')
 CT(swap.member,S a(abc),b(bc);a.swap(b);return b==abc&&a==bc;)
 CT(swap.free,S a(abc),b(bc);std::swap(a,b);return b==abc&&a==bc;)
 CT(copy.partial,T out[3]{};return S(abc).copy(out,2,1)==2&&View(out)==bc;)
 CR(copy.invalid,throws<out_of_range>([]{T out[3]{};(void)S(abc).copy(out,2,4);}))
 CR(substr.suffix,S(abc).substr(1)==bc)
 CR(substr.prefix,S(abc).substr(0,2)==ab)
 CR(substr.invalid,throws<out_of_range>([]{(void)S(abc).substr(4);}))
 CR(compare.object,S(abc).compare(S(bc))<0)
 CR(compare.slice,S(abc).compare(1,2,S(bc))==0)
 CR(compare.both_slices,S(abc).compare(1,1,S(bc),0,1)==0)
 CR(compare.c_string,S(abc).compare(abc)==0)
 CR(compare.pointer_slice,S(abc).compare(1,2,bc)==0)
 CR(compare.pointer_count,S(abc).compare(0,2,abc,2)==0)
 CR(starts_with.view,S(abc).starts_with(View(ab)))
 CR(starts_with.char,S(abc).starts_with(T('a')))
 CR(starts_with.pointer,S(abc).starts_with(ab))
 CR(ends_with.view,S(abc).ends_with(View(bc)))
 CR(ends_with.char,S(abc).ends_with(T('c')))
 CR(ends_with.pointer,S(abc).ends_with(bc))
#define SEARCH_TEXT(fn,token,ch,pos,expected,index) \
 CR(fn.object,S(abc).fn(S(token))==expected) \
 CR(fn.pointer_count,S(abc).fn(token,pos,2)==expected) \
 CR(fn.pointer,S(abc).fn(token)==expected) \
 CR(fn.char,S(abc).fn(T(ch))==index) \
 CR(fn.empty_haystack,S().fn(token)==S::npos)
 SEARCH_TEXT(find,bc,'b',0,1,1)
 SEARCH_TEXT(rfind,bc,'b',S::npos,1,1)
 SEARCH_TEXT(find_first_of,bc,'b',0,1,1)
 SEARCH_TEXT(find_last_of,bc,'b',S::npos,2,1)
 SEARCH_TEXT(find_first_not_of,bc,'a',0,0,1)
 SEARCH_TEXT(find_last_not_of,bc,'c',S::npos,0,1)
#undef SEARCH_TEXT
 CMP(S(abc),S(bc))
 CR(equal.pointer,S(abc)==abc)
 CR(spaceship.pointer,(S(abc)<=>bc)<0)
 CR(hash.equal,hash<S>{}(S(abc))==hash<S>{}(S(abc)))
 };
 RETURNS
}
template<class T> auto views_text(){
 using V=basic_string_view<T>;
 static constexpr T abc[]{'a','b','c',0},bc[]{'b','c',0},ab[]{'a','b',0};
 static constexpr Test tests[]={
 CT(remove_prefix.one,V a(abc);a.remove_prefix(1);return a==bc;)
 CT(remove_suffix.one,V a(abc);a.remove_suffix(1);return a==ab;)
 CT(remove_prefix.all,V a(abc);a.remove_prefix(a.size());return a.empty();)
 CT(remove_suffix.all,V a(abc);a.remove_suffix(a.size());return a.empty();)
 };
 RETURNS
}
template<class T> auto strings(){
 using S=basic_string<T>;
 using V=basic_string_view<T>;
 using A=allocator<T>;
 static constexpr T abc[]{'a','b','c',0},bc[]{'b','c',0},ab[]{'a','b',0},a[]{'a',0},c[]{'c',0};
 static constexpr Test tests[]={
 CR(ctor.allocator,S(A{}).empty())
 CR(ctor.fill,S(3,T('a'))==S({T('a'),T('a'),T('a')}))
 CR(ctor.substr,S(S(abc),1)==bc)
 CR(ctor.substr_count,S(S(abc),0,2)==ab)
 CT(ctor.move,S x(abc);return S(std::move(x))==abc;)
 CR(ctor.copy_allocator,S(S(abc),A{})==abc)
 CT(ctor.move_allocator,S x(abc);return S(std::move(x),A{})==abc;)
 CR(ctor.initializer_list,S({T('a'),T('b')})==ab)
 CR(ctor.view,S(V(abc))==abc)
 CR(ctor.view_slice,S(V(abc),1,2)==bc)
 CT(operator_assign.move,S s,x(abc);s=std::move(x);return s==abc;)
 CT(operator_assign.pointer,S s;s=abc;return s==abc;)
 CT(operator_assign.char,S s;s=T('a');return s==a;)
 CT(operator_assign.list,S s;s={T('a'),T('b')};return s==ab;)
 CT(operator_assign.view,S s;s=V(abc);return s==abc;)
 CR(get_allocator.equal,S().get_allocator()==A{})
 CT(begin.const,const S s(abc);return *s.begin()=='a';)
 CT(end.const,const S s(abc);return s.end()==s.begin()+3;)
 CT(rbegin.const,const S s(abc);return *s.rbegin()=='c';)
 CT(rend.const,const S s(abc);return s.rend()==s.rbegin()+3;)
 CT(subscript.const,const S s(abc);return s[0]=='a';)
 CT(subscript.terminator,const S s(abc);return s[3]==0;)
 CT(at.const,const S s(abc);return s.at(0)=='a';)
 CT(front.const,const S s(abc);return s.front()=='a';)
 CT(back.const,const S s(abc);return s.back()=='c';)
 CT(data.const,const S s(abc);return s.data()[3]==0;)
 CT(data.write,S s(abc);s.data()[0]='b';return s[0]=='b';)
 CR(c_str.terminated,S(abc).c_str()[3]==0)
 CR(view.conversion,V(S(abc))==abc)
 CR(capacity.sufficient,S(abc).capacity()>=3)
 CT(reserve.grow,S s(abc);s.reserve(256);return s.capacity()>=256&&s==abc;)
 CT(shrink_to_fit.preserve,S s(abc);s.shrink_to_fit();return s==abc;)
 CT(clear.nonempty,S s(abc);s.clear();return s.empty();)
 CT(resize.shrink,S s(abc);s.resize(2);return s==ab;)
 CT(resize.fill,S s(ab);s.resize(3,'c');return s==abc;)
 CT(push_back.char,S s(ab);s.push_back('c');return s==abc;)
 CT(pop_back.char,S s(abc);s.pop_back();return s==ab;)
#define MUTATE(label,init,result,...) CT(label,S s(init);s.__VA_ARGS__;return s==result;)
 MUTATE(assign.object,c,abc,assign(S(abc)))
 MUTATE(assign.slice,c,bc,assign(S(abc),1,2))
 MUTATE(assign.pointer_count,c,ab,assign(abc,2))
 MUTATE(assign.pointer,c,abc,assign(abc))
 MUTATE(assign.fill,c,a,assign(1,'a'))
 MUTATE(assign.range,c,abc,assign(abc,abc+3))
 MUTATE(assign.list,c,ab,assign({'a','b'}))
 MUTATE(assign.view,c,abc,assign(V(abc)))
 MUTATE(assign.view_slice,c,bc,assign(V(abc),1,2))
 CT(assign.copy_object,S s,x(abc);s.assign(x);return s==abc;)
 MUTATE(append.object,a,abc,append(S(bc)))
 MUTATE(append.slice,a,abc,append(S(abc),1,2))
 MUTATE(append.pointer_count,a,abc,append(bc,2))
 MUTATE(append.pointer,a,abc,append(bc))
 MUTATE(append.fill,ab,abc,append(1,'c'))
 MUTATE(append.range,a,abc,append(bc,bc+2))
 MUTATE(append.list,a,abc,append({'b','c'}))
 MUTATE(append.view,a,abc,append(V(bc)))
 MUTATE(append.view_slice,a,abc,append(V(abc),1,2))
 MUTATE(plus_assign.object,a,abc,operator+=(S(bc)))
 MUTATE(plus_assign.char,ab,abc,operator+=(T('c')))
 MUTATE(plus_assign.pointer,a,abc,operator+=(bc))
 MUTATE(plus_assign.list,a,abc,operator+=({'b','c'}))
 MUTATE(plus_assign.view,a,abc,operator+=(V(bc)))
 MUTATE(insert.object,c,abc,insert(0,S(ab)))
 MUTATE(insert.slice,c,abc,insert(0,S(abc),0,2))
 MUTATE(insert.pointer_count,c,abc,insert(0,abc,2))
 MUTATE(insert.pointer,c,abc,insert(0,ab))
 MUTATE(insert.fill,bc,abc,insert(0,1,'a'))
 MUTATE(insert.iterator,bc,abc,insert(s.begin(),'a'))
 MUTATE(insert.iterator_fill,bc,abc,insert(s.begin(),1,'a'))
 MUTATE(insert.range,c,abc,insert(s.begin(),ab,ab+2))
 MUTATE(insert.list,c,abc,insert(s.begin(),{'a','b'}))
 MUTATE(insert.view,c,abc,insert(0,V(ab)))
 MUTATE(insert.view_slice,c,abc,insert(0,V(abc),0,2))
 MUTATE(erase.slice,abc,bc,erase(0,1))
 MUTATE(erase.iterator,abc,ab,erase(s.end()-1))
 MUTATE(erase.range,abc,c,erase(s.begin(),s.begin()+2))
 MUTATE(replace.object,bc,abc,replace(0,1,S(ab)))
 MUTATE(replace.slice,bc,abc,replace(0,1,S(abc),0,2))
 MUTATE(replace.pointer_count,bc,abc,replace(0,1,abc,2))
 MUTATE(replace.pointer,bc,abc,replace(0,1,ab))
 MUTATE(replace.fill,bc,c,replace(0,2,1,'c'))
 MUTATE(replace.iterator_object,bc,abc,replace(s.begin(),s.begin()+1,S(ab)))
 MUTATE(replace.iterator_pointer_count,bc,abc,replace(s.begin(),s.begin()+1,abc,2))
 MUTATE(replace.iterator_pointer,bc,abc,replace(s.begin(),s.begin()+1,ab))
 MUTATE(replace.iterator_fill,bc,c,replace(s.begin(),s.end(),1,'c'))
 MUTATE(replace.range,bc,abc,replace(s.begin(),s.begin()+1,ab,ab+2))
 MUTATE(replace.list,bc,abc,replace(s.begin(),s.begin()+1,{'a','b'}))
 MUTATE(replace.view,bc,abc,replace(0,1,V(ab)))
 MUTATE(replace.view_slice,bc,abc,replace(0,1,V(abc),0,2))
 MUTATE(replace.iterator_view,bc,abc,replace(s.begin(),s.begin()+1,V(ab)))
#undef MUTATE
 CT(erase.free,S s(abc);return std::erase(s,T('a'))==1&&s==bc;)
 CT(erase_if.free,S s(abc);return std::erase_if(s,[](T ch){return ch=='c';})==1&&s==ab;)
 CR(insert.invalid,throws<out_of_range>([]{S(abc).insert(4,a);}))
 CR(erase.invalid,throws<out_of_range>([]{S(abc).erase(4,1);}))
 CR(replace.invalid,throws<out_of_range>([]{S(abc).replace(4,1,a);}))
 CR(compare.view,S(abc).compare(V(abc))==0)
 CR(compare.view_slice,S(abc).compare(1,2,V(bc))==0)
 CR(compare.view_both_slices,S(abc).compare(1,1,V(bc),0,1)==0)
 CR(find.view,S(abc).find(V(bc))==1)
 CR(rfind.view,S(abc).rfind(V(bc))==1)
 CR(find_first_of.view,S(abc).find_first_of(V(bc))==1)
 CR(find_last_of.view,S(abc).find_last_of(V(bc))==2)
 CR(find_first_not_of.view,S(abc).find_first_not_of(V(bc))==0)
 CR(find_last_not_of.view,S(abc).find_last_not_of(V(bc))==0)
 CT(plus.copy_copy,const S x(a),y(bc);return x+y==abc;)
 CT(plus.move_copy,const S y(bc);return S(a)+y==abc;)
 CT(plus.copy_move,const S x(a);return x+S(bc)==abc;)
 CR(plus.move_move,S(a)+S(bc)==abc)
 CT(plus.pointer_copy,const S y(bc);return a+y==abc;)
 CR(plus.pointer_move,a+S(bc)==abc)
 CT(plus.copy_pointer,const S x(a);return x+bc==abc;)
 CR(plus.move_pointer,S(a)+bc==abc)
 CT(plus.char_copy,const S y(bc);return T('a')+y==abc;)
 CR(plus.char_move,T('a')+S(bc)==abc)
 CT(plus.copy_char,const S x(ab);return x+T('c')==abc;)
 CR(plus.move_char,S(ab)+T('c')==abc)
 };
 RETURNS
}
template<class T> auto char_traits_checks(){
 using C=char_traits<T>;
 static constexpr T abc[]{'a','b','c',0};
 static constexpr Test tests[]={
 CT(assign.one,T c{};C::assign(c,T('a'));return c=='a';)
 CT(assign.count,T s[2]{};C::assign(s,2,T('a'));return s[0]=='a'&&s[1]=='a';)
 CR(eq.same,C::eq('a','a'))
 CR(lt.ascending,C::lt('a','b'))
 CR(compare.lexical,C::compare(abc,abc+1,2)<0)
 CR(length.terminated,C::length(abc)==3)
 CR(find.present,C::find(abc,3,'b')==abc+1)
 CR(find.absent,C::find(abc,3,'d')==nullptr)
 CT(move.overlap,T s[]{'a','b','c'};C::move(s+1,s,2);return s[1]=='a'&&s[2]=='b';)
 CT(copy.separate,T s[3]{};C::copy(s,abc,3);return C::compare(s,abc,3)==0;)
 CR(to_char_type.roundtrip,C::to_char_type(C::to_int_type('b'))=='b')
 CR(to_int_type.distinct,C::to_int_type('b')!=C::to_int_type('a'))
 CR(eq_int_type.same,C::eq_int_type(C::to_int_type('a'),C::to_int_type('a')))
 CR(eof.distinct,C::eof()!=C::to_int_type('a'))
 CR(not_eof.eof,C::not_eof(C::eof())!=C::eof())
 CR(not_eof.normal,C::not_eof(C::to_int_type('a'))==C::to_int_type('a'))
 };
 RETURNS
}

template<class T> auto string_io(){
 using S=basic_string<T>;
 using V=basic_string_view<T>;
 using In=basic_istringstream<T>;
 using Out=basic_ostringstream<T>;
 static constexpr T abc[]{'a','b','c',0};
 static constexpr T number[]{'4','2',0};
 static constexpr Test tests[]={
 CT(stream_insert.string,Out out;out<<S(abc);return out.str()==abc;)
 CT(stream_insert.view,Out out;out<<V(abc);return out.str()==abc;)
 CT(stream_extract.string,In in{S(abc)};S s;in>>s;return s==abc;)
 CT(getline.stream,In in{S(abc)};S s;std::getline(in,s);return s==abc;)
 CT(getline.move,S s;std::getline(In{S(abc)},s);return s==abc;)
 CT(getline.delimiter,In in{S(abc)};S s;std::getline(in,s,T('b'));return s==S(1,'a');)
 CT(getline.move_delimiter,S s;std::getline(In{S(abc)},s,T('b'));return s==S(1,'a');)
#define PARSE(fn) \
 CR(fn.valid,fn(S(number))==42) \
 CR(fn.invalid,throws<invalid_argument>([]{(void)fn(S(abc));})) \
 CR(fn.overflow,throws<out_of_range>([]{(void)fn(S(6000,'9'));}))
 PARSE(stoi)
 PARSE(stol)
 PARSE(stoll)
 PARSE(stoul)
 PARSE(stoull)
 PARSE(stof)
 PARSE(stod)
 PARSE(stold)
#undef PARSE
 };
 RETURNS
}
inline constexpr Test text_conversions[]={
#define STRINGIFY(kind,sample) \
 CR(to_string.kind,stod(std::to_string(sample))==42) \
 CR(to_wstring.kind,stod(std::to_wstring(sample))==42)
 STRINGIFY(int,42)
 STRINGIFY(unsigned_int,42U)
 STRINGIFY(long,42L)
 STRINGIFY(unsigned_long,42UL)
 STRINGIFY(long_long,42LL)
 STRINGIFY(unsigned_long_long,42ULL)
 STRINGIFY(float,42.0f)
 STRINGIFY(double,42.0)
 STRINGIFY(long_double,42.0L)
#undef STRINGIFY
 CR(literal.string,"a\0b"s.size()==3)
 CR(literal.wstring,L"a\0b"s.size()==3)
 CR(literal.u8string,u8"a\0b"s.size()==3)
 CR(literal.u16string,u"a\0b"s.size()==3)
 CR(literal.u32string,U"a\0b"s.size()==3)
 CR(literal.string_view,"a\0b"sv.size()==3)
 CR(literal.wstring_view,L"a\0b"sv.size()==3)
 CR(literal.u8string_view,u8"a\0b"sv.size()==3)
 CR(literal.u16string_view,u"a\0b"sv.size()==3)
 CR(literal.u32string_view,U"a\0b"sv.size()==3)
};
