#define ALG_BIT(type, op, label, ...) ALG_ENTRY("std.bit." #op "." #type "." #label, using T=std::type; [[maybe_unused]] constexpr int n=std::numeric_limits<T>::digits; volatile T input=static_cast<T>(label);T x=input;return (__VA_ARGS__);)
#define ALG_BITS(T) \
 ALG_BIT(T,bit_cast,13,std::bit_cast<std::make_signed_t<T>>(x)==13) \
 ALG_BIT(T,has_single_bit,0,!std::has_single_bit(x)) \
 ALG_BIT(T,has_single_bit,8,std::has_single_bit(x)) \
 ALG_BIT(T,has_single_bit,9,!std::has_single_bit(x)) \
 ALG_BIT(T,bit_ceil,0,std::bit_ceil(x)==1) \
 ALG_BIT(T,bit_ceil,9,std::bit_ceil(x)==16) \
 ALG_BIT(T,bit_floor,0,std::bit_floor(x)==0) \
 ALG_BIT(T,bit_floor,9,std::bit_floor(x)==8) \
 ALG_BIT(T,bit_width,0,std::bit_width(x)==0) \
 ALG_BIT(T,bit_width,9,std::bit_width(x)==4) \
 ALG_BIT(T,rotl,3,std::rotl(x,2)==12) \
 ALG_BIT(T,rotl,1,std::rotl(x,-1)==(T(1)<<(n-1))) \
 ALG_BIT(T,rotr,1,std::rotr(x,n+1)==(T(1)<<(n-1))) \
 ALG_BIT(T,rotr,3,std::rotr(x,-2)==12) \
 ALG_BIT(T,countl_zero,0,std::countl_zero(x)==n) \
 ALG_BIT(T,countl_zero,8,std::countl_zero(x)==n-4) \
 ALG_BIT(T,countl_one,0,std::countl_one(T(~x))==n) \
 ALG_BIT(T,countl_one,8,std::countl_one(T(~x))==n-4) \
 ALG_BIT(T,countr_zero,0,std::countr_zero(x)==n) \
 ALG_BIT(T,countr_zero,8,std::countr_zero(x)==3) \
 ALG_BIT(T,countr_one,0,std::countr_one(T(~x))==n) \
 ALG_BIT(T,countr_one,7,std::countr_one(x)==3) \
 ALG_BIT(T,popcount,0,std::popcount(x)==0) \
 ALG_BIT(T,popcount,13,std::popcount(x)==3)
ALG_BITS(uint8_t)
ALG_BITS(uint16_t)
ALG_BITS(uint32_t)
ALG_BITS(uint64_t)
#undef ALG_BITS
#undef ALG_BIT
ALG_ENTRY("std.bit.endian.uint32_t.native",
  auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(std::uint32_t(0x12345678));
  if(std::endian::native==std::endian::little)return bytes.front()==0x78;
  if(std::endian::native==std::endian::big)return bytes.front()==0x12;
  return bytes.front()!=0x78 && bytes.front()!=0x12;)
#define ALG_INTEGER(type, op, label, ...) ALG_ENTRY("std.numeric." #op "." #type "." #label, using T=std::type;return (__VA_ARGS__);)
#define ALG_INTEGERS(kind) \
 ALG_INTEGER(kind,gcd,positive,std::gcd(T(18),T(24))==6) \
 ALG_INTEGER(kind,gcd,zero,std::gcd(T(0),T(0))==0) \
 ALG_INTEGER(kind,lcm,positive,std::lcm(T(18),T(24))==72) \
 ALG_INTEGER(kind,lcm,zero,std::lcm(T(0),T(9))==0) \
 ALG_INTEGER(kind,midpoint,odd,std::midpoint(T(2),T(5))==3) \
 ALG_INTEGER(kind,midpoint,reverse,std::midpoint(T(5),T(2))==4) \
 ALG_INTEGER(kind,midpoint,maximum,std::midpoint(std::numeric_limits<T>::max(),std::numeric_limits<T>::max())==std::numeric_limits<T>::max())
ALG_INTEGERS(int8_t)
ALG_INTEGERS(int16_t)
ALG_INTEGERS(int32_t)
ALG_INTEGERS(int64_t)
ALG_INTEGERS(uint8_t)
ALG_INTEGERS(uint16_t)
ALG_INTEGERS(uint32_t)
ALG_INTEGERS(uint64_t)
#undef ALG_INTEGERS
#undef ALG_INTEGER
ALG_ENTRY("std.numeric.midpoint.int_pointer.odd",int a[4]{};return std::midpoint(a+0,a+3)==a+1;)
#define ALG_MINMAX(prefix,ns) \
 ALG_ENTRY(prefix "min.int.pair",return ns::min(7,3)==3;) \
 ALG_ENTRY(prefix "min.int.comparator",return ns::min(7,3,std::greater<int>{})==7;) \
 ALG_ENTRY(prefix "min.int.list",return ns::min({7,1,3})==1;) \
 ALG_ENTRY(prefix "min.int.list_compare",return ns::min({7,1,3},std::greater<int>{})==7;) \
 ALG_ENTRY(prefix "max.int.pair",return ns::max(7,3)==7;) \
 ALG_ENTRY(prefix "max.int.comparator",return ns::max(7,3,std::greater<int>{})==3;) \
 ALG_ENTRY(prefix "max.int.list",return ns::max({7,1,3})==7;) \
 ALG_ENTRY(prefix "max.int.list_compare",return ns::max({7,1,3},std::greater<int>{})==1;) \
 ALG_ENTRY(prefix "minmax.int.pair",int a=7,b=3;auto [x,y]=ns::minmax(a,b);return x==3&&y==7;) \
 ALG_ENTRY(prefix "minmax.int.comparator",int a=7,b=3;auto [x,y]=ns::minmax(a,b,std::greater<int>{});return x==7&&y==3;) \
 ALG_ENTRY(prefix "minmax.int.list",auto [x,y]=ns::minmax({7,1,3});return x==1&&y==7;) \
 ALG_ENTRY(prefix "minmax.int.list_compare",auto [x,y]=ns::minmax({7,1,3},std::greater<int>{});return x==7&&y==1;) \
 ALG_ENTRY(prefix "clamp.int.below",return ns::clamp(1,3,5)==3;) \
 ALG_ENTRY(prefix "clamp.int.above",return ns::clamp(7,3,5)==5;) \
 ALG_ENTRY(prefix "clamp.int.between",return ns::clamp(4,3,5)==4;) \
 ALG_ENTRY(prefix "clamp.int.comparator",return ns::clamp(7,5,3,std::greater<int>{})==5;)
ALG_MINMAX("std.algorithm.",std)
ALG_MINMAX("std.ranges.",std::ranges)
#undef ALG_MINMAX
