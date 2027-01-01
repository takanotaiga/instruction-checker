#define LIMITS(T,L) \
EXPECT(limits.L.min.order, numeric_limits<T>::min()<=numeric_limits<T>::max()) \
EXPECT(limits.L.lowest.sign,numeric_limits<T>::lowest()<=T(0)) \
EXPECT(limits.L.max.positive,numeric_limits<T>::max()>T(0)) \
EXPECT(limits.L.digits.positive,numeric_limits<T>::digits>0) \
EXPECT(limits.L.is_signed.compile_time,numeric_limits<T>::is_signed==is_signed_v<T>) \
EXPECT(limits.L.is_integer.compile_time,numeric_limits<T>::is_integer==is_integral_v<T>) \
EXPECT(limits.L.is_exact.compile_time,numeric_limits<T>::is_exact==is_integral_v<T>) \
EXPECT(limits.L.is_bounded.compile_time,numeric_limits<T>::is_bounded) \
EXPECT(limits.L.is_modulo.compile_time,numeric_limits<T>::is_modulo==(is_unsigned_v<T>&&!is_same_v<T,bool>)) \
EXPECT(limits.L.radix.binary,numeric_limits<T>::radix==2) \
EXPECT(limits.L.digits10.range,numeric_limits<T>::digits10>=0&&numeric_limits<T>::digits10<=numeric_limits<T>::digits) \
EXPECT(limits.L.max_digits10.range,numeric_limits<T>::max_digits10>=numeric_limits<T>::digits10||is_integral_v<T>) \
EXPECT(limits.L.min_exponent.range,numeric_limits<T>::min_exponent<=0) \
EXPECT(limits.L.min_exponent10.range,numeric_limits<T>::min_exponent10<=0) \
EXPECT(limits.L.max_exponent.range,numeric_limits<T>::max_exponent>=0) \
EXPECT(limits.L.max_exponent10.range,numeric_limits<T>::max_exponent10>=0) \
EXPECT(limits.L.has_infinity.compile_time,numeric_limits<T>::has_infinity==is_floating_point_v<T>) \
EXPECT(limits.L.has_quiet_NaN.compile_time,numeric_limits<T>::has_quiet_NaN==is_floating_point_v<T>) \
EXPECT(limits.L.is_specialized.compile_time,numeric_limits<T>::is_specialized)
LIMITS(int8_t,int8_t)
LIMITS(uint8_t,uint8_t)
LIMITS(int16_t,int16_t)
LIMITS(uint16_t,uint16_t)
LIMITS(int32_t,int32_t)
LIMITS(uint32_t,uint32_t)
LIMITS(int64_t,int64_t)
LIMITS(uint64_t,uint64_t)
LIMITS(float,float)
LIMITS(double,double)
LIMITS(Extended,long_double)
LIMITS(bool,bool)
LIMITS(char,char)
LIMITS(wchar_t,wchar_t)
LIMITS(char8_t,char8_t)
LIMITS(char16_t,char16_t)
LIMITS(char32_t,char32_t)
LIMITS(short,short)
LIMITS(int,int)
LIMITS(long,long)
LIMITS(unsigned,unsigned)
#undef LIMITS
#define FLOAT_LIMIT(T,L) \
EXPECT(limits.L.epsilon.unit,T(1)+numeric_limits<T>::epsilon()>T(1)) \
EXPECT(limits.L.round_error.range,numeric_limits<T>::round_error()<=1) \
EXPECT(limits.L.infinity.infinite,isinf(numeric_limits<T>::infinity())) \
EXPECT(limits.L.quiet_NaN.nan,isnan(numeric_limits<T>::quiet_NaN())) \
EXPECT(limits.L.signaling_NaN.nan,isnan(numeric_limits<T>::signaling_NaN())) \
EXPECT(limits.L.has_signaling_NaN.compile_time,numeric_limits<T>::has_signaling_NaN) \
EXPECT(limits.L.round_style.nearest,numeric_limits<T>::round_style==round_to_nearest) \
EXPECT(limits.L.denorm_min.nonnegative,numeric_limits<T>::denorm_min()>=0)
FLOAT_LIMIT(float,float)
FLOAT_LIMIT(double,double)
FLOAT_LIMIT(Extended,long_double)
#undef FLOAT_LIMIT
EXPECT(ratio.intmax_t.ratio_add.compile_time,ratio_equal_v<ratio_add<ratio<1,3>,ratio<1,6>>,ratio<1,2>>)
EXPECT(ratio.intmax_t.ratio_subtract.compile_time,ratio_equal_v<ratio_subtract<ratio<1,3>,ratio<1,6>>,ratio<1,6>>)
EXPECT(ratio.intmax_t.ratio_multiply.compile_time,ratio_equal_v<ratio_multiply<ratio<1,3>,ratio<1,6>>,ratio<1,18>>)
EXPECT(ratio.intmax_t.ratio_divide.compile_time,ratio_equal_v<ratio_divide<ratio<1,3>,ratio<1,6>>,ratio<2>>)
EXPECT(ratio.intmax_t.ratio_not_equal.compile_time,ratio_not_equal_v<ratio<1>,ratio<2>>)
EXPECT(ratio.intmax_t.ratio_less.compile_time,ratio_less_v<ratio<1>,ratio<2>>)
EXPECT(ratio.intmax_t.ratio_less_equal.compile_time,ratio_less_equal_v<ratio<1>,ratio<1>>)
EXPECT(ratio.intmax_t.ratio_greater.compile_time,ratio_greater_v<ratio<2>,ratio<1>>)
EXPECT(ratio.intmax_t.ratio_greater_equal.compile_time,ratio_greater_equal_v<ratio<2>,ratio<2>>)
#define ENGINE(E) \
PROBE(random.E.seed.repeat,E a(7);auto x=a();a.seed(7);return a()==x;) \
PROBE(random.E.discard.two,E a(7),b(7);a.discard(2);b();b();return a()==b();) \
PROBE(random.E.generate.range,E a(7);auto x=a();return x>=E::min()&&x<=E::max();) \
PROBE(random.E.stream.roundtrip,E a(7),b;stringstream s;s<<a;s>>b;return a==b;)
ENGINE(minstd_rand0)
ENGINE(minstd_rand)
ENGINE(mt19937)
ENGINE(mt19937_64)
ENGINE(ranlux24_base)
ENGINE(ranlux48_base)
ENGINE(ranlux24)
ENGINE(ranlux48)
ENGINE(knuth_b)
ENGINE(default_random_engine)
ENGINE(BitsEngine)
#undef ENGINE
PROBE(random.seed_seq.generate.fixed,seed_seq a{1,2},b{1,2};array<uint32_t,4> x{},y{};a.generate(x.begin(),x.end());b.generate(y.begin(),y.end());return x==y;)
PROBE(random.seed_seq.param.roundtrip,seed_seq a{1,2};vector<unsigned> x;a.param(back_inserter(x));return x==vector<unsigned>{1,2};)
EXPECT(random.seed_seq.size.empty,seed_seq{}.size()==0)
PROBE(random.random_device.generate.range,random_device r;auto x=r();return x>=r.min()&&x<=r.max();)
EXPECT(random.random_device.entropy.nonnegative,random_device{}.entropy()>=0)
// Compare the same overload with identical seeds. The implicit and explicit
// parameter overloads need not consume engine values in the same order.
#define DIST(D,T) \
PROBE(random.D.T.sample.range,mt19937 g(7);D<T> d;auto x=d(g);return x>=d.min()&&x<=d.max();) \
PROBE(random.D.T.reset.repeat,mt19937 g(7);D<T> d;auto x=d(g);d.reset();g.seed(7);return d(g)==x;) \
PROBE(random.D.T.sample.explicit_param,mt19937 g(7),h(7);D<T> d,e;return d(g,d.param())==e(h,e.param());) \
PROBE(random.D.T.param.construct,D<T> d,e(d.param());return d.param()==e.param();) \
PROBE(random.D.T.stream.roundtrip,D<T> d,e;stringstream s;s<<d;s>>e;return !s.fail()&&d.param()==e.param();) \
PROBE(random.D.T.param.roundtrip,D<T> d;auto p=d.param();d.param(p);return d.param()==p;)
#define REAL_DIST(D) DIST(D,float) DIST(D,double) DIST(D,Extended)
#define INT_DIST(D) DIST(D,int) DIST(D,long)
INT_DIST(uniform_int_distribution)
INT_DIST(binomial_distribution)
INT_DIST(geometric_distribution)
INT_DIST(negative_binomial_distribution)
INT_DIST(poisson_distribution)
INT_DIST(discrete_distribution)
REAL_DIST(uniform_real_distribution)
REAL_DIST(exponential_distribution)
REAL_DIST(gamma_distribution)
REAL_DIST(weibull_distribution)
REAL_DIST(extreme_value_distribution)
REAL_DIST(normal_distribution)
REAL_DIST(lognormal_distribution)
REAL_DIST(chi_squared_distribution)
REAL_DIST(cauchy_distribution)
REAL_DIST(fisher_f_distribution)
REAL_DIST(student_t_distribution)
REAL_DIST(piecewise_constant_distribution)
REAL_DIST(piecewise_linear_distribution)
#undef INT_DIST
#undef REAL_DIST
#undef DIST
PROBE(random.bernoulli_distribution.bool.zero,mt19937 g;return !bernoulli_distribution(0)(g);)
PROBE(random.bernoulli_distribution.bool.one,mt19937 g;return bernoulli_distribution(1)(g);)
PROBE(random.double.generate_canonical.range,mt19937 g;auto n=generate_canonical<double,53>(g);return n>=0&&n<1;)
#define VAL(T,op,...) PROBE(valarray.T.op.normal,valarray<T> a{1,2,3}; __VA_ARGS__)
#define VALS(T) \
VAL(T,size,return a.size()==3;) \
VAL(T,resize,a.resize(2,9);return a[1]==9;) \
VAL(T,swap,valarray<T> b{4};a.swap(b);return a[0]==4;) \
VAL(T,begin,return *begin(a)==1;) \
VAL(T,end,return end(a)-begin(a)==3;) \
VAL(T,min,return a.min()==1;) \
VAL(T,max,return a.max()==3;) \
VAL(T,sum,return a.sum()==6;) \
VAL(T,shift,return a.shift(1)[2]==0;) \
VAL(T,cshift,return a.cshift(1)[2]==1;) \
VAL(T,apply,return a.apply(+[](T x){return T(x+x);})[2]==6;) \
VAL(T,slice,a[slice(0,2,2)]=T(5);return a[2]==5;) \
VAL(T,gslice,a[gslice(0,{2},{1})]=T(4);return a[1]==4;) \
VAL(T,mask,a[a>2]=T(0);return a[2]==0;) \
VAL(T,indirect,a[valarray<size_t>{0,1}]=T(8);return a[1]==8;)
VALS(int)
VALS(double)
#undef VALS
VAL(int,add,return (a+int(2))[1]==4;)
VAL(int,add_assign,a+=int(2);return a[1]==4;)
VAL(int,sub,return (a-int(2))[1]==0;)
VAL(int,sub_assign,a-=int(2);return a[1]==0;)
VAL(int,mul,return (a*int(2))[1]==4;)
VAL(int,mul_assign,a*=int(2);return a[1]==4;)
VAL(int,div,return (a/int(2))[1]==1;)
VAL(int,div_assign,a/=int(2);return a[1]==1;)
VAL(int,mod,return (a%int(2))[1]==0;)
VAL(int,mod_assign,a%=int(2);return a[1]==0;)
VAL(int,xor,return (a^int(2))[1]==0;)
VAL(int,xor_assign,a^=int(2);return a[1]==0;)
VAL(int,and,return (a&int(2))[1]==2;)
VAL(int,and_assign,a&=int(2);return a[1]==2;)
VAL(int,or,return (a|int(2))[1]==2;)
VAL(int,or_assign,a|=int(2);return a[1]==2;)
VAL(int,left,return (a<<int(2))[1]==8;)
VAL(int,left_assign,a<<=int(2);return a[1]==8;)
VAL(int,right,return (a>>int(2))[1]==0;)
VAL(int,right_assign,a>>=int(2);return a[1]==0;)
VAL(int,eq,return (a==int(2))[1]==true;)
VAL(int,ne,return (a!=int(2))[1]==false;)
VAL(int,lt,return (a<int(2))[1]==false;)
VAL(int,gt,return (a>int(2))[1]==false;)
VAL(int,le,return (a<=int(2))[1]==true;)
VAL(int,ge,return (a>=int(2))[1]==true;)
VAL(int,logical_and,return (a&&int(2))[1]==true;)
VAL(int,logical_or,return (a||int(2))[1]==true;)
VAL(double,add,return (a+double(2))[1]==4;)
VAL(double,add_assign,a+=double(2);return a[1]==4;)
VAL(double,sub,return (a-double(2))[1]==0;)
VAL(double,sub_assign,a-=double(2);return a[1]==0;)
VAL(double,mul,return (a*double(2))[1]==4;)
VAL(double,mul_assign,a*=double(2);return a[1]==4;)
VAL(double,div,return (a/double(2))[1]==1;)
VAL(double,div_assign,a/=double(2);return a[1]==1;)
VAL(double,eq,return (a==double(2))[1]==true;)
VAL(double,ne,return (a!=double(2))[1]==false;)
VAL(double,lt,return (a<double(2))[1]==false;)
VAL(double,gt,return (a>double(2))[1]==false;)
VAL(double,le,return (a<=double(2))[1]==true;)
VAL(double,ge,return (a>=double(2))[1]==true;)
VAL(double,logical_and,return (a&&double(2))[1]==true;)
VAL(double,logical_or,return (a||double(2))[1]==true;)
VAL(double,abs,return abs(std::abs(a)[0]-std::abs(1.0))<1e-12;)
VAL(double,acos,return abs(std::acos(a)[0]-std::acos(1.0))<1e-12;)
VAL(double,asin,return abs(std::asin(a)[0]-std::asin(1.0))<1e-12;)
VAL(double,atan,return abs(std::atan(a)[0]-std::atan(1.0))<1e-12;)
VAL(double,cos,return abs(std::cos(a)[0]-std::cos(1.0))<1e-12;)
VAL(double,cosh,return abs(std::cosh(a)[0]-std::cosh(1.0))<1e-12;)
VAL(double,exp,return abs(std::exp(a)[0]-std::exp(1.0))<1e-12;)
VAL(double,log,return abs(std::log(a)[0]-std::log(1.0))<1e-12;)
VAL(double,log10,return abs(std::log10(a)[0]-std::log10(1.0))<1e-12;)
VAL(double,sin,return abs(std::sin(a)[0]-std::sin(1.0))<1e-12;)
VAL(double,sinh,return abs(std::sinh(a)[0]-std::sinh(1.0))<1e-12;)
VAL(double,sqrt,return abs(std::sqrt(a)[0]-std::sqrt(1.0))<1e-12;)
VAL(double,tan,return abs(std::tan(a)[0]-std::tan(1.0))<1e-12;)
VAL(double,tanh,return abs(std::tanh(a)[0]-std::tanh(1.0))<1e-12;)
#undef VAL
PROBE(complex.float.real.normal,using T=float;using C=complex<T>;C z(3,4);return real(z)==3;)
PROBE(complex.float.imag.normal,using T=float;using C=complex<T>;C z(3,4);return imag(z)==4;)
PROBE(complex.float.abs.normal,using T=float;using C=complex<T>;C z(3,4);return abs(z)==5;)
PROBE(complex.float.arg.normal,using T=float;using C=complex<T>;C z(3,4);return abs(arg(z)-atan2(T(4),T(3)))<1e-5;)
PROBE(complex.float.norm.normal,using T=float;using C=complex<T>;C z(3,4);return norm(z)==25;)
PROBE(complex.float.conj.normal,using T=float;using C=complex<T>;C z(3,4);return conj(z)==C(3,-4);)
PROBE(complex.float.proj.normal,using T=float;using C=complex<T>;C z(3,4);return proj(z)==z;)
PROBE(complex.float.polar.normal,using T=float;using C=complex<T>;return polar(T(3),T(0))==C(3);)
PROBE(complex.float.add.normal,using T=float;using C=complex<T>;C z(3,4);return z+C(1,2)==C(4,6);)
PROBE(complex.float.sub.normal,using T=float;using C=complex<T>;C z(3,4);return z-C(1,2)==C(2,2);)
PROBE(complex.float.mul.normal,using T=float;using C=complex<T>;C z(3,4);return z*C(1,2)==C(-5,10);)
PROBE(complex.float.div.normal,using T=float;using C=complex<T>;C z(3,4);return z/C(1)==z;)
PROBE(complex.float.pow.normal,using T=float;using C=complex<T>;C z(3,4);return abs(pow(z,T(2))-C(-7,24))<1e-4;)
PROBE(complex.float.acos.real_axis,using T=float;T x=0.5;return abs(std::acos(complex<T>(x))-std::acos(x))<1e-5;)
PROBE(complex.float.asin.real_axis,using T=float;T x=0.5;return abs(std::asin(complex<T>(x))-std::asin(x))<1e-5;)
PROBE(complex.float.atan.real_axis,using T=float;T x=0.5;return abs(std::atan(complex<T>(x))-std::atan(x))<1e-5;)
PROBE(complex.float.acosh.real_axis,using T=float;T x=2;return abs(std::acosh(complex<T>(x))-std::acosh(x))<1e-5;)
PROBE(complex.float.asinh.real_axis,using T=float;T x=0.5;return abs(std::asinh(complex<T>(x))-std::asinh(x))<1e-5;)
PROBE(complex.float.atanh.real_axis,using T=float;T x=0.5;return abs(std::atanh(complex<T>(x))-std::atanh(x))<1e-5;)
PROBE(complex.float.cos.real_axis,using T=float;T x=0.5;return abs(std::cos(complex<T>(x))-std::cos(x))<1e-5;)
PROBE(complex.float.cosh.real_axis,using T=float;T x=0.5;return abs(std::cosh(complex<T>(x))-std::cosh(x))<1e-5;)
PROBE(complex.float.exp.real_axis,using T=float;T x=0.5;return abs(std::exp(complex<T>(x))-std::exp(x))<1e-5;)
PROBE(complex.float.log.real_axis,using T=float;T x=0.5;return abs(std::log(complex<T>(x))-std::log(x))<1e-5;)
PROBE(complex.float.log10.real_axis,using T=float;T x=0.5;return abs(std::log10(complex<T>(x))-std::log10(x))<1e-5;)
PROBE(complex.float.sin.real_axis,using T=float;T x=0.5;return abs(std::sin(complex<T>(x))-std::sin(x))<1e-5;)
PROBE(complex.float.sinh.real_axis,using T=float;T x=0.5;return abs(std::sinh(complex<T>(x))-std::sinh(x))<1e-5;)
PROBE(complex.float.sqrt.real_axis,using T=float;T x=0.5;return abs(std::sqrt(complex<T>(x))-std::sqrt(x))<1e-5;)
PROBE(complex.float.tan.real_axis,using T=float;T x=0.5;return abs(std::tan(complex<T>(x))-std::tan(x))<1e-5;)
PROBE(complex.float.tanh.real_axis,using T=float;T x=0.5;return abs(std::tanh(complex<T>(x))-std::tanh(x))<1e-5;)
PROBE(complex.double.real.normal,using T=double;using C=complex<T>;C z(3,4);return real(z)==3;)
PROBE(complex.double.imag.normal,using T=double;using C=complex<T>;C z(3,4);return imag(z)==4;)
PROBE(complex.double.abs.normal,using T=double;using C=complex<T>;C z(3,4);return abs(z)==5;)
PROBE(complex.double.arg.normal,using T=double;using C=complex<T>;C z(3,4);return abs(arg(z)-atan2(T(4),T(3)))<1e-5;)
PROBE(complex.double.norm.normal,using T=double;using C=complex<T>;C z(3,4);return norm(z)==25;)
PROBE(complex.double.conj.normal,using T=double;using C=complex<T>;C z(3,4);return conj(z)==C(3,-4);)
PROBE(complex.double.proj.normal,using T=double;using C=complex<T>;C z(3,4);return proj(z)==z;)
PROBE(complex.double.polar.normal,using T=double;using C=complex<T>;return polar(T(3),T(0))==C(3);)
PROBE(complex.double.add.normal,using T=double;using C=complex<T>;C z(3,4);return z+C(1,2)==C(4,6);)
PROBE(complex.double.sub.normal,using T=double;using C=complex<T>;C z(3,4);return z-C(1,2)==C(2,2);)
PROBE(complex.double.mul.normal,using T=double;using C=complex<T>;C z(3,4);return z*C(1,2)==C(-5,10);)
PROBE(complex.double.div.normal,using T=double;using C=complex<T>;C z(3,4);return z/C(1)==z;)
PROBE(complex.double.pow.normal,using T=double;using C=complex<T>;C z(3,4);return abs(pow(z,T(2))-C(-7,24))<1e-4;)
PROBE(complex.double.acos.real_axis,using T=double;T x=0.5;return abs(std::acos(complex<T>(x))-std::acos(x))<1e-5;)
PROBE(complex.double.asin.real_axis,using T=double;T x=0.5;return abs(std::asin(complex<T>(x))-std::asin(x))<1e-5;)
PROBE(complex.double.atan.real_axis,using T=double;T x=0.5;return abs(std::atan(complex<T>(x))-std::atan(x))<1e-5;)
PROBE(complex.double.acosh.real_axis,using T=double;T x=2;return abs(std::acosh(complex<T>(x))-std::acosh(x))<1e-5;)
PROBE(complex.double.asinh.real_axis,using T=double;T x=0.5;return abs(std::asinh(complex<T>(x))-std::asinh(x))<1e-5;)
PROBE(complex.double.atanh.real_axis,using T=double;T x=0.5;return abs(std::atanh(complex<T>(x))-std::atanh(x))<1e-5;)
PROBE(complex.double.cos.real_axis,using T=double;T x=0.5;return abs(std::cos(complex<T>(x))-std::cos(x))<1e-5;)
PROBE(complex.double.cosh.real_axis,using T=double;T x=0.5;return abs(std::cosh(complex<T>(x))-std::cosh(x))<1e-5;)
PROBE(complex.double.exp.real_axis,using T=double;T x=0.5;return abs(std::exp(complex<T>(x))-std::exp(x))<1e-5;)
PROBE(complex.double.log.real_axis,using T=double;T x=0.5;return abs(std::log(complex<T>(x))-std::log(x))<1e-5;)
PROBE(complex.double.log10.real_axis,using T=double;T x=0.5;return abs(std::log10(complex<T>(x))-std::log10(x))<1e-5;)
PROBE(complex.double.sin.real_axis,using T=double;T x=0.5;return abs(std::sin(complex<T>(x))-std::sin(x))<1e-5;)
PROBE(complex.double.sinh.real_axis,using T=double;T x=0.5;return abs(std::sinh(complex<T>(x))-std::sinh(x))<1e-5;)
PROBE(complex.double.sqrt.real_axis,using T=double;T x=0.5;return abs(std::sqrt(complex<T>(x))-std::sqrt(x))<1e-5;)
PROBE(complex.double.tan.real_axis,using T=double;T x=0.5;return abs(std::tan(complex<T>(x))-std::tan(x))<1e-5;)
PROBE(complex.double.tanh.real_axis,using T=double;T x=0.5;return abs(std::tanh(complex<T>(x))-std::tanh(x))<1e-5;)
PROBE(complex.Extended.real.normal,using T=Extended;using C=complex<T>;C z(3,4);return real(z)==3;)
PROBE(complex.Extended.imag.normal,using T=Extended;using C=complex<T>;C z(3,4);return imag(z)==4;)
PROBE(complex.Extended.abs.normal,using T=Extended;using C=complex<T>;C z(3,4);return abs(z)==5;)
PROBE(complex.Extended.arg.normal,using T=Extended;using C=complex<T>;C z(3,4);return abs(arg(z)-atan2(T(4),T(3)))<1e-5;)
PROBE(complex.Extended.norm.normal,using T=Extended;using C=complex<T>;C z(3,4);return norm(z)==25;)
PROBE(complex.Extended.conj.normal,using T=Extended;using C=complex<T>;C z(3,4);return conj(z)==C(3,-4);)
PROBE(complex.Extended.proj.normal,using T=Extended;using C=complex<T>;C z(3,4);return proj(z)==z;)
PROBE(complex.Extended.polar.normal,using T=Extended;using C=complex<T>;return polar(T(3),T(0))==C(3);)
PROBE(complex.Extended.add.normal,using T=Extended;using C=complex<T>;C z(3,4);return z+C(1,2)==C(4,6);)
PROBE(complex.Extended.sub.normal,using T=Extended;using C=complex<T>;C z(3,4);return z-C(1,2)==C(2,2);)
PROBE(complex.Extended.mul.normal,using T=Extended;using C=complex<T>;C z(3,4);return z*C(1,2)==C(-5,10);)
PROBE(complex.Extended.div.normal,using T=Extended;using C=complex<T>;C z(3,4);return z/C(1)==z;)
PROBE(complex.Extended.pow.normal,using T=Extended;using C=complex<T>;C z(3,4);return abs(pow(z,T(2))-C(-7,24))<1e-4;)
PROBE(complex.Extended.acos.real_axis,using T=Extended;T x=0.5;return abs(std::acos(complex<T>(x))-std::acos(x))<1e-5;)
PROBE(complex.Extended.asin.real_axis,using T=Extended;T x=0.5;return abs(std::asin(complex<T>(x))-std::asin(x))<1e-5;)
PROBE(complex.Extended.atan.real_axis,using T=Extended;T x=0.5;return abs(std::atan(complex<T>(x))-std::atan(x))<1e-5;)
PROBE(complex.Extended.acosh.real_axis,using T=Extended;T x=2;return abs(std::acosh(complex<T>(x))-std::acosh(x))<1e-5;)
PROBE(complex.Extended.asinh.real_axis,using T=Extended;T x=0.5;return abs(std::asinh(complex<T>(x))-std::asinh(x))<1e-5;)
PROBE(complex.Extended.atanh.real_axis,using T=Extended;T x=0.5;return abs(std::atanh(complex<T>(x))-std::atanh(x))<1e-5;)
PROBE(complex.Extended.cos.real_axis,using T=Extended;T x=0.5;return abs(std::cos(complex<T>(x))-std::cos(x))<1e-5;)
PROBE(complex.Extended.cosh.real_axis,using T=Extended;T x=0.5;return abs(std::cosh(complex<T>(x))-std::cosh(x))<1e-5;)
PROBE(complex.Extended.exp.real_axis,using T=Extended;T x=0.5;return abs(std::exp(complex<T>(x))-std::exp(x))<1e-5;)
PROBE(complex.Extended.log.real_axis,using T=Extended;T x=0.5;return abs(std::log(complex<T>(x))-std::log(x))<1e-5;)
PROBE(complex.Extended.log10.real_axis,using T=Extended;T x=0.5;return abs(std::log10(complex<T>(x))-std::log10(x))<1e-5;)
PROBE(complex.Extended.sin.real_axis,using T=Extended;T x=0.5;return abs(std::sin(complex<T>(x))-std::sin(x))<1e-5;)
PROBE(complex.Extended.sinh.real_axis,using T=Extended;T x=0.5;return abs(std::sinh(complex<T>(x))-std::sinh(x))<1e-5;)
PROBE(complex.Extended.sqrt.real_axis,using T=Extended;T x=0.5;return abs(std::sqrt(complex<T>(x))-std::sqrt(x))<1e-5;)
PROBE(complex.Extended.tan.real_axis,using T=Extended;T x=0.5;return abs(std::tan(complex<T>(x))-std::tan(x))<1e-5;)
PROBE(complex.Extended.tanh.real_axis,using T=Extended;T x=0.5;return abs(std::tanh(complex<T>(x))-std::tanh(x))<1e-5;)

#define DIST_OBS(D,T,F,expected,...) \
 PROBE(random.D.T.F.custom,D<T> d(__VA_ARGS__);return observed(d.F(),(expected));) \
 PROBE(random.D.T.param.F,D<T> d(__VA_ARGS__);return observed(d.param().F(),(expected));)
#define INT_OBS(T) \
 DIST_OBS(uniform_int_distribution,T,a,3,3,8) \
 DIST_OBS(uniform_int_distribution,T,b,8,3,8) \
 DIST_OBS(binomial_distribution,T,t,5,5,0.25) \
 DIST_OBS(binomial_distribution,T,p,0.25,5,0.25) \
 DIST_OBS(geometric_distribution,T,p,0.25,0.25) \
 DIST_OBS(negative_binomial_distribution,T,k,5,5,0.25) \
 DIST_OBS(negative_binomial_distribution,T,p,0.25,5,0.25) \
 DIST_OBS(poisson_distribution,T,mean,5,5) \
 DIST_OBS(discrete_distribution,T,probabilities,(vector<double>{0.25,0.75}),{1.,3.})
INT_OBS(int)
INT_OBS(long)
#undef INT_OBS
#define REAL_OBS(T) \
 DIST_OBS(uniform_real_distribution,T,a,3,3,8) \
 DIST_OBS(uniform_real_distribution,T,b,8,3,8) \
 DIST_OBS(exponential_distribution,T,lambda,3,3) \
 DIST_OBS(gamma_distribution,T,alpha,3,3,5) \
 DIST_OBS(gamma_distribution,T,beta,5,3,5) \
 DIST_OBS(weibull_distribution,T,a,3,3,5) \
 DIST_OBS(weibull_distribution,T,b,5,3,5) \
 DIST_OBS(extreme_value_distribution,T,a,3,3,5) \
 DIST_OBS(extreme_value_distribution,T,b,5,3,5) \
 DIST_OBS(normal_distribution,T,mean,3,3,5) \
 DIST_OBS(normal_distribution,T,stddev,5,3,5) \
 DIST_OBS(lognormal_distribution,T,m,3,3,5) \
 DIST_OBS(lognormal_distribution,T,s,5,3,5) \
 DIST_OBS(chi_squared_distribution,T,n,3,3) \
 DIST_OBS(cauchy_distribution,T,a,3,3,5) \
 DIST_OBS(cauchy_distribution,T,b,5,3,5) \
 DIST_OBS(fisher_f_distribution,T,m,3,3,5) \
 DIST_OBS(fisher_f_distribution,T,n,5,3,5) \
 DIST_OBS(student_t_distribution,T,n,3,3) \
 DIST_OBS(piecewise_constant_distribution,T,intervals,(vector<T>{0,1,2}),{0,1,2},[](T){return T(1);}) \
 DIST_OBS(piecewise_constant_distribution,T,densities,(vector<T>{0.5,0.5}),{0,1,2},[](T){return T(1);}) \
 DIST_OBS(piecewise_linear_distribution,T,intervals,(vector<T>{0,1,2}),{0,1,2},[](T){return T(1);}) \
 DIST_OBS(piecewise_linear_distribution,T,densities,(vector<T>{0.5,0.5,0.5}),{0,1,2},[](T){return T(1);})
REAL_OBS(float)
REAL_OBS(double)
REAL_OBS(Extended)
#undef REAL_OBS
#undef DIST_OBS
EXPECT(random.bernoulli_distribution.bool.p,bernoulli_distribution(0.25).p()==0.25)
EXPECT(random.bernoulli_distribution.bool.param.p,bernoulli_distribution(0.25).param().p()==0.25)
EXPECT(random.bernoulli_distribution.bool.min,!bernoulli_distribution{}.min())
EXPECT(random.bernoulli_distribution.bool.max,bernoulli_distribution{}.max())
PROBE(random.bernoulli_distribution.bool.reset,bernoulli_distribution d(1);mt19937 g(4);d.reset();return d(g);)
PROBE(random.bernoulli_distribution.bool.param.assign,bernoulli_distribution d;d.param(bernoulli_distribution::param_type(1));return d.p()==1;)
PROBE(random.bernoulli_distribution.bool.sample.explicit_param,bernoulli_distribution d;mt19937 g(7);return d(g,bernoulli_distribution::param_type(1));)
PROBE(random.bernoulli_distribution.bool.stream.roundtrip,bernoulli_distribution d(0.25),e;stringstream s;s<<d;s>>e;return !s.fail()&&d.param()==e.param();)
EXPECT(random.ranlux24.base.initial,ranlux24{}.base()==ranlux24_base{})
EXPECT(random.ranlux48.base.initial,ranlux48{}.base()==ranlux48_base{})
EXPECT(random.BitsEngine.base.initial,BitsEngine{}.base()==mt19937{})
PROBE(random.knuth_b.base.initial,minstd_rand0 g;g.discard(257);return knuth_b{}.base()==g;)

#define COMPLEX_CASE(T,op,...) PROBE(complex.T.op,using C=complex<T>;C z(3,4); __VA_ARGS__)
#define COMPLEX_EXTRA(T) \
 COMPLEX_CASE(T,real.member,return z.real()==3;) \
 COMPLEX_CASE(T,imag.member,return z.imag()==4;) \
 COMPLEX_CASE(T,real.setter,z.real(7);return z==C(7,4);) \
 COMPLEX_CASE(T,imag.setter,z.imag(7);return z==C(3,7);) \
 COMPLEX_CASE(T,assign.scalar,z=T(9);return z==C(9,0);) \
 COMPLEX_CASE(T,positive.unary,return +z==C(3,4);) \
 COMPLEX_CASE(T,negative.unary,return -z==C(-3,-4);) \
 COMPLEX_CASE(T,add_assign.complex,z+=C(1,2);return z==C(4,6);) \
 COMPLEX_CASE(T,sub_assign.complex,z-=C(1,2);return z==C(2,2);) \
 COMPLEX_CASE(T,mul_assign.complex,z*=C(1,2);return z==C(-5,10);) \
 COMPLEX_CASE(T,div_assign.complex,z/=C(0,1);return z==C(4,-3);) \
 COMPLEX_CASE(T,add_assign.scalar,z+=T(2);return z==C(5,4);) \
 COMPLEX_CASE(T,sub_assign.scalar,z-=T(2);return z==C(1,4);) \
 COMPLEX_CASE(T,mul_assign.scalar,z*=T(2);return z==C(6,8);) \
 COMPLEX_CASE(T,div_assign.scalar,z/=T(2);return z==C(1.5,2);) \
 COMPLEX_CASE(T,add.scalar_left,return T(2)+z==C(5,4);) \
 COMPLEX_CASE(T,sub.scalar_left,return T(2)-z==C(-1,-4);) \
 COMPLEX_CASE(T,mul.scalar_left,return T(2)*z==C(6,8);) \
 COMPLEX_CASE(T,div.scalar_left,return abs(T(25)/z-C(3,-4))<1e-5;) \
 COMPLEX_CASE(T,add.scalar_right,return z+T(2)==C(5,4);) \
 COMPLEX_CASE(T,sub.scalar_right,return z-T(2)==C(1,4);) \
 COMPLEX_CASE(T,mul.scalar_right,return z*T(2)==C(6,8);) \
 COMPLEX_CASE(T,div.scalar_right,return z/T(2)==C(1.5,2);) \
 COMPLEX_CASE(T,ne.scalar,return z!=T(3);) \
 COMPLEX_CASE(T,pow.complex,return abs(pow(z,C(2))-C(-7,24))<1e-4;) \
 COMPLEX_CASE(T,pow.scalar_left,return abs(pow(T(1),z)-C(1))<1e-5;) \
 COMPLEX_CASE(T,stream.roundtrip,stringstream s;s<<z;C w;s>>w;return !s.fail()&&w==z;)
COMPLEX_EXTRA(float)
COMPLEX_EXTRA(double)
COMPLEX_EXTRA(Extended)
#undef COMPLEX_EXTRA
#undef COMPLEX_CASE
PROBE(complex.float.literal.imaginary,using namespace std::complex_literals;return 3if==complex<float>(0,3);)
PROBE(complex.double.literal.imaginary,using namespace std::complex_literals;return 3i==complex<double>(0,3);)
PROBE(complex.Extended.literal.imaginary,using namespace std::complex_literals;return 3il==complex<Extended>(0,3);)
EXPECT(valarray.slice.start,slice(1,2,3).start()==1)
EXPECT(valarray.slice.size,slice(1,2,3).size()==2)
EXPECT(valarray.slice.stride,slice(1,2,3).stride()==3)
EXPECT(valarray.gslice.start,gslice(1,{2},{3}).start()==1)
EXPECT(valarray.gslice.size,gslice(1,{2},{3}).size()[0]==2)
EXPECT(valarray.gslice.stride,gslice(1,{2},{3}).stride()[0]==3)
#define VAL_EXTRA(T,op,...) PROBE(valarray.T.op,valarray<T> a{1,2,3}; __VA_ARGS__)
#define VAL_OPS(T) \
 VAL_EXTRA(T,positive.unary,return (+a)[1]==2;) \
 VAL_EXTRA(T,negative.unary,return (-a)[1]==-2;) \
 VAL_EXTRA(T,not.logical,return !(!a)[1];) \
 VAL_EXTRA(T,assign.scalar,a=T(7);return a.sum()==21;) \
 VAL_EXTRA(T,assign.initializer,a={4,5,6};return a.sum()==15;) \
 VAL_EXTRA(T,apply.by_reference,return a.apply(+[](const T& x){return T(x+1);})[1]==3;) \
 VAL_EXTRA(T,swap.free,valarray<T> b{4};std::swap(a,b);return a[0]==4&&b.size()==3;) \
 VAL_EXTRA(T,index.slice_const,valarray<T> b=as_const(a)[slice(0,2,2)];return b[1]==3;) \
 VAL_EXTRA(T,index.gslice_const,valarray<T> b=as_const(a)[gslice(0,{2},{2})];return b[1]==3;) \
 VAL_EXTRA(T,index.mask_const,valarray<T> b=as_const(a)[a>T(1)];return b[0]==2;) \
 VAL_EXTRA(T,index.indirect_const,valarray<T> b=as_const(a)[valarray<size_t>{2,0}];return b[0]==3;)
VAL_OPS(int)
VAL_OPS(double)
#undef VAL_OPS
VAL_EXTRA(int,complement.unary,return (~a)[1]==~2;)
VAL_EXTRA(double,pow.array,return std::pow(a,a)[1]==4;)
VAL_EXTRA(double,pow.scalar_left,return std::pow(2.,a)[2]==8;)
VAL_EXTRA(double,pow.scalar_right,return std::pow(a,2.)[2]==9;)
VAL_EXTRA(double,atan2.array,return abs(std::atan2(a,a)[1]-atan2(2.,2.))<1e-12;)
VAL_EXTRA(double,atan2.scalar_left,return abs(std::atan2(2.,a)[2]-atan2(2.,3.))<1e-12;)
VAL_EXTRA(double,atan2.scalar_right,return abs(std::atan2(a,2.)[2]-atan2(3.,2.))<1e-12;)
#undef VAL_EXTRA
