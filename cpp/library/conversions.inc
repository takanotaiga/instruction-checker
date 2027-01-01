// Integer charconv must preserve the destination on error.
#define CHAR_INT(T,L) \
 PROBE(charconv.L.to_chars.decimal,char b[32];auto r=to_chars(b,b+32,T(42));return r.ec==errc{}&&string_view(b,r.ptr-b)=="42";) \
 PROBE(charconv.L.to_chars.hex,char b[32];auto r=to_chars(b,b+32,T(42),16);return r.ec==errc{}&&string_view(b,r.ptr-b)=="2a";) \
 PROBE(charconv.L.to_chars.binary,char b[32];auto r=to_chars(b,b+32,T(42),2);return r.ec==errc{}&&string_view(b,r.ptr-b)=="101010";) \
 PROBE(charconv.L.to_chars.small_buffer,char b[1];return to_chars(b,b+1,T(42)).ec==errc::value_too_large;) \
 PROBE(charconv.L.from_chars.prefix,T x{};constexpr char b[]="42!";auto r=from_chars(b,b+3,x);return r.ec==errc{}&&r.ptr==b+2&&x==42;) \
 PROBE(charconv.L.from_chars.base36,T x{};constexpr char b[]="z";return from_chars(b,b+1,x,36).ec==errc{}&&x==35;) \
 PROBE(charconv.L.from_chars.invalid,T x{7};constexpr char b[]="+1";return from_chars(b,b+2,x).ec==errc::invalid_argument&&x==7;) \
 PROBE(charconv.L.from_chars.overflow,T x{7};constexpr char b[]="9999999999999999999999999";return from_chars(b,end(b)-1,x).ec==errc::result_out_of_range&&x==7;) \
 PROBE(charconv.L.roundtrip.max,T n=numeric_limits<T>::max(),x{};char b[80];auto r=to_chars(b,b+80,n);return r.ec==errc{}&&from_chars(b,r.ptr,x).ec==errc{}&&n==x;) \
 PROBE(charconv.L.roundtrip.min,T n=numeric_limits<T>::min(),x{};char b[80];auto r=to_chars(b,b+80,n);return r.ec==errc{}&&from_chars(b,r.ptr,x).ec==errc{}&&n==x;)
CHAR_INT(char,char)
CHAR_INT(int8_t,int8_t)
CHAR_INT(uint8_t,uint8_t)
CHAR_INT(int16_t,int16_t)
CHAR_INT(uint16_t,uint16_t)
CHAR_INT(int32_t,int32_t)
CHAR_INT(uint32_t,uint32_t)
CHAR_INT(int64_t,int64_t)
CHAR_INT(uint64_t,uint64_t)
CHAR_INT(long,long)
CHAR_INT(unsigned_long,unsigned_long)
CHAR_INT(long_long,long_long)
CHAR_INT(unsigned_long_long,unsigned_long_long)
#undef CHAR_INT
#define CHAR_FLOAT(T,L) \
PROBE(charconv.L.to_chars.shortest,char b[32];auto r=to_chars(b,b+32,T(1.5));return r.ec==errc{}&&string_view(b,r.ptr-b)=="1.5";) \
PROBE(charconv.L.to_chars.fixed,char b[32];auto r=to_chars(b,b+32,T(1.5),chars_format::fixed,2);return r.ec==errc{}&&string_view(b,r.ptr-b)=="1.50";) \
PROBE(charconv.L.to_chars.scientific,char b[32];auto r=to_chars(b,b+32,T(1.5),chars_format::scientific);return r.ec==errc{}&&string_view(b,r.ptr-b)=="1.5e+00";)

#define CHAR_PARSE(T,L) \
PROBE(charconv.L.from_chars.general,T x{};constexpr char b[]="-1.5";auto r=from_chars(b,b+4,x);return r.ec==errc{}&&x==T(-1.5);) \
PROBE(charconv.L.from_chars.hex,T x{};constexpr char b[]="1.8p+1";auto r=from_chars(b,b+6,x,chars_format::hex);return r.ec==errc{}&&x==T(3);) \
PROBE(charconv.L.from_chars.invalid,T x{7};constexpr char b[]="bad";return from_chars(b,b+3,x).ec==errc::invalid_argument&&x==7;)
CHAR_FLOAT(float,float)
CHAR_FLOAT(double,double)
CHAR_FLOAT(Extended,long_double)
#undef CHAR_FLOAT
#if defined(IC_PARSE_FLOAT)
CHAR_PARSE(float,float)
#else
UNSUPPORTED(charconv.float.from_chars.general)
UNSUPPORTED(charconv.float.from_chars.hex)
UNSUPPORTED(charconv.float.from_chars.invalid)
#endif
#if defined(IC_PARSE_DOUBLE)
CHAR_PARSE(double,double)
#else
UNSUPPORTED(charconv.double.from_chars.general)
UNSUPPORTED(charconv.double.from_chars.hex)
UNSUPPORTED(charconv.double.from_chars.invalid)
#endif
#if defined(IC_PARSE_EXTENDED)
CHAR_PARSE(Extended,long_double)
#else
UNSUPPORTED(charconv.long_double.from_chars.general)
UNSUPPORTED(charconv.long_double.from_chars.hex)
UNSUPPORTED(charconv.long_double.from_chars.invalid)
#endif
#undef CHAR_PARSE

#define BITS(N,op,...) PROBE(bitset.bits##N.op,bitset<N> a(5);__VA_ARGS__)
#define BIT_MATRIX(N) \
BITS(N,size.width,return a.size()==N;) \
BITS(N,count.set,return a.count()==2;) \
BITS(N,all.partial,return !a.all();) \
BITS(N,any.partial,return a.any();) \
BITS(N,none.partial,return !a.none();) \
BITS(N,test.clear,return !a.test(1);) \
BITS(N,test.exception,try{(void)a.test(N);}catch(const out_of_range&){return true;}return false;) \
BITS(N,set.all,return a.set().all();) \
BITS(N,set.index,return a.set(1).to_ulong()==7;) \
BITS(N,reset.all,return a.reset().none();) \
BITS(N,reset.index,return a.reset(2).to_ulong()==1;) \
BITS(N,flip.all,return a.flip().count()==N-2;) \
BITS(N,flip.index,return a.flip(1).to_ulong()==7;) \
BITS(N,index.assign,a[1]=true;return a.test(1);) \
BITS(N,index.flip,a[1].flip();return a.test(1);) \
BITS(N,to_string.suffix,return a.to_string().ends_with("101");) \
BITS(N,to_ulong.small,return a.to_ulong()==5;) \
BITS(N,to_ullong.small,return a.to_ullong()==5;) \
BITS(N,and.mask,return (a&bitset<N>(3)).to_ulong()==1;) \
BITS(N,or.mask,return (a|bitset<N>(3)).to_ulong()==7;) \
BITS(N,xor.mask,return (a^bitset<N>(3)).to_ulong()==6;) \
BITS(N,complement.mask,return (~a).count()==N-2;) \
BITS(N,left_shift.width,return (a<<N).none();) \
BITS(N,right_shift.width,return (a>>N).none();) \
BITS(N,left_assign.one,a<<=1;return a.to_ulong()==10;) \
BITS(N,right_assign.one,a>>=1;return a.to_ulong()==2;) \
BITS(N,and_assign.mask,a&=bitset<N>(3);return a.to_ulong()==1;) \
BITS(N,or_assign.mask,a|=bitset<N>(3);return a.to_ulong()==7;) \
BITS(N,xor_assign.mask,a^=bitset<N>(3);return a.to_ulong()==6;) \
BITS(N,stream.roundtrip,stringstream s;s<<a;bitset<N> b;s>>b;return a==b;)
BIT_MATRIX(8)
BIT_MATRIX(32)
BIT_MATRIX(64)
BIT_MATRIX(65)
#undef BIT_MATRIX
#undef BITS
PROBE(bitset.bits128.to_ullong.overflow,bitset<128> b;b.set(100);try{(void)b.to_ullong();}catch(const overflow_error&){return true;}return false;)
EXPECT(bitset.bits0.all.empty,bitset<0>().all())
EXPECT(bitset.bits0.none.empty,bitset<0>().none())
