// Stream state and unformatted operations use private buffers so results do
// not depend on a terminal or alter the report on stdout.
#define STREAM_PROBE(Char,id,...) PROBE(io.Char.id, \
 using T [[maybe_unused]]=Char; using S [[maybe_unused]]=basic_string<T>; \
 using V [[maybe_unused]]=basic_string_view<T>; using B [[maybe_unused]]=basic_stringbuf<T>; \
 using In [[maybe_unused]]=basic_istringstream<T>;using Out [[maybe_unused]]=basic_ostringstream<T>; \
 using Both [[maybe_unused]]=basic_stringstream<T>;using Traits [[maybe_unused]]=char_traits<T>; \
 [[maybe_unused]] constexpr T abc[]={'a','b','c',0}; \
 [[maybe_unused]] constexpr T digits[]={'4','2',0}; \
 __VA_ARGS__)
#define IO(id,...) STREAM_PROBE(char,id,__VA_ARGS__) STREAM_PROBE(wchar_t,id,__VA_ARGS__)
EXPECT(io.cin.buffer,cin.rdbuf()!=nullptr)
EXPECT(io.cout.buffer,cout.rdbuf()!=nullptr)
EXPECT(io.cerr.buffer,cerr.rdbuf()!=nullptr)
EXPECT(io.clog.buffer,clog.rdbuf()!=nullptr)
EXPECT(io.wcin.buffer,wcin.rdbuf()!=nullptr)
EXPECT(io.wcout.buffer,wcout.rdbuf()!=nullptr)
EXPECT(io.wcerr.buffer,wcerr.rdbuf()!=nullptr)
EXPECT(io.wclog.buffer,wclog.rdbuf()!=nullptr)
EXPECT(io.io_errc.category,make_error_code(io_errc::stream).category()==iostream_category())
EXPECT(io.io_errc.condition,make_error_condition(io_errc::stream).category()==iostream_category())
EXPECT(io.ios_base.failure,ios_base::failure("io failure").code()==io_errc::stream)
PROBE(io.ios_base.init,ios_base::Init guard;return cout.good();)
PROBE(io.ios_base.xalloc,int n=ios_base::xalloc();return ios_base::xalloc()>n;)
PROBE(io.ios_base.sync_with_stdio,bool old=ios_base::sync_with_stdio(true);bool active=ios_base::sync_with_stdio(old);return active;)
IO(ios.flags.get,Out s;return (s.flags()&ios::dec)!=0;)
IO(ios.flags.set,Out s;s.flags(ios::hex);return s.flags()==ios::hex;)
IO(ios.setf.add,Out s;s.setf(ios::showbase);return (s.flags()&ios::showbase)!=0;)
IO(ios.setf.mask,Out s;s.setf(ios::hex,ios::basefield);return (s.flags()&ios::basefield)==ios::hex;)
IO(ios.unsetf.clear,Out s;s.unsetf(ios::dec);return !(s.flags()&ios::dec);)
IO(ios.precision.get,Out s;return s.precision()==6;)
IO(ios.precision.set,Out s;s.precision(3);return s.precision()==3;)
IO(ios.width.get,Out s;return s.width()==0;)
IO(ios.width.set,Out s;s.width(7);return s.width()==7;)
IO(ios.register_callback.imbue,Out s;int n=ios_base::xalloc();s.register_callback([](ios_base::event e,ios_base& b,int n){if(e==ios_base::imbue_event)b.iword(n)=1;},n);s.imbue(locale::classic());return s.iword(n)==1;)
IO(ios.iword.initial,Out s;return s.iword(ios_base::xalloc())==0;)
IO(ios.pword.store,Out s;int n=ios_base::xalloc();s.pword(n)=&n;return s.pword(n)==&n;)
IO(ios.imbue.classic,Out s;s.imbue(locale::classic());return s.getloc()==locale::classic();)
IO(ios.getloc.default_locale,Out s;return s.getloc()==locale{};)
IO(ios.bool.good,In s;return bool(s);)
IO(ios.not.fail,In s;s.setstate(ios::failbit);return !s;)
IO(ios.good.initial,In s;return s.good();)
IO(ios.eof.exhausted,In s;s.peek();return s.eof();)
IO(ios.fail.bad_input,In s{S(abc)};int x;s>>x;return s.fail();)
IO(ios.bad.badbit,In s;s.setstate(ios::badbit);return s.bad();)
IO(ios.rdstate.initial,In s;return s.rdstate()==ios::goodbit;)
IO(ios.clear.recover,In s;s.setstate(ios::failbit);s.clear();return s.good();)
IO(ios.setstate.combine,In s;s.setstate(ios::eofbit);s.setstate(ios::badbit);return s.rdstate()==(ios::eofbit|ios::badbit);)
IO(ios.exceptions.default_mask,In s;return s.exceptions()==ios::goodbit;)
IO(ios.exceptions.throw,In s;s.exceptions(ios::failbit);try{s.setstate(ios::failbit);}catch(const ios_base::failure&){return true;}return false;)
IO(ios.tie.get,In s;return s.tie()==nullptr;)
IO(ios.tie.set,Out out;In s;s.tie(&out);return s.tie()==&out;)
IO(ios.rdbuf.get,In s;return s.rdbuf()!=nullptr;)
IO(ios.rdbuf.set,B a,b;basic_istream<T> s(&a);return s.rdbuf(&b)==&a&&s.rdbuf()==&b;)
IO(ios.copyfmt.precision,Out a,b;a.precision(3);b.copyfmt(a);return b.precision()==3;)
IO(ios.fill.get,Out s;return s.fill()==' ';)
IO(ios.fill.set,Out s;s.fill('*');return s.fill()=='*';)
IO(ios.narrow.ascii,Out s;return s.narrow(T('a'),'?')=='a';)
IO(ios.widen.ascii,Out s;return s.widen('a')==T('a');)
IO(fpos.state,typename Traits::pos_type p(7);p.state(mbstate_t{});auto state=p.state();return mbsinit(&state)!=0;)
IO(fpos.add,typename Traits::pos_type p(7);return p+streamoff(2)==typename Traits::pos_type(9);)
IO(fpos.subtract,typename Traits::pos_type p(7);return p-streamoff(2)==typename Traits::pos_type(5);)
IO(fpos.distance,typename Traits::pos_type p(7);return p-typename Traits::pos_type(4)==3;)
IO(fpos.add_assign,typename Traits::pos_type p(7);p+=2;return streamoff(p)==9;)
IO(fpos.subtract_assign,typename Traits::pos_type p(7);p-=2;return streamoff(p)==5;)
IO(streambuf.pubimbue.classic,B b;b.pubimbue(locale::classic());return b.getloc()==locale::classic();)
IO(streambuf.getloc.default_locale,B b;return b.getloc()==locale{};)
IO(streambuf.pubsetbuf.base,struct Buf:basic_streambuf<T>{};Buf b;return b.pubsetbuf(nullptr,0)==&b;)
IO(streambuf.pubseekoff.begin,B b{S(abc)};return b.pubseekoff(1,ios::beg,ios::in)==streampos(1)&&b.sgetc()=='b';)
IO(streambuf.pubseekpos.second,B b{S(abc)};return b.pubseekpos(streampos(1),ios::in)==streampos(1)&&b.sgetc()=='b';)
IO(streambuf.pubsync.success,B b;return b.pubsync()==0;)
IO(streambuf.in_avail.nonempty,B b{S(abc)};return b.in_avail()==3;)
IO(streambuf.snextc.second,B b{S(abc)};return b.snextc()=='b';)
IO(streambuf.sbumpc.advance,B b{S(abc)};return b.sbumpc()=='a'&&b.sgetc()=='b';)
IO(streambuf.sgetc.first,B b{S(abc)};return b.sgetc()=='a';)
IO(streambuf.sgetc.empty,B b;return b.sgetc()==Traits::eof();)
IO(streambuf.sgetn.partial,B b{S(abc)};T out[4]{};return b.sgetn(out,4)==3&&S(out)==abc;)
IO(streambuf.sputbackc.same,B b{S(abc)};b.sbumpc();return b.sputbackc('a')=='a';)
IO(streambuf.sungetc.first,B b{S(abc)};b.sbumpc();return b.sungetc()=='a';)
IO(streambuf.sputc.single,B b;return b.sputc('z')=='z'&&b.str()==S(1,'z');)
IO(streambuf.sputn.multiple,B b;return b.sputn(abc,3)==3&&b.str()==abc;)
IO(istream.sentry.noskip,In s{S(abc)};typename In::sentry check(s,true);return bool(check);)
IO(istream.gcount.last,In s{S(abc)};s.get();return s.gcount()==1;)
IO(istream.get.single,In s{S(abc)};return s.get()=='a';)
IO(istream.get.reference,In s{S(abc)};T x{};s.get(x);return x=='a';)
IO(istream.get.buffer,In s{S(abc)};T x[4]{};s.get(x,4);return S(x)==abc;)
IO(istream.get.delimiter,In s{S(abc)};T x[4]{};s.get(x,4,'b');return S(x)==S(1,'a')&&s.peek()=='b';)
IO(istream.get.streambuf,In s{S(abc)};B b;s.get(b);return b.str()==abc;)
IO(istream.get.streambuf_delimiter,In s{S(abc)};B b;s.get(b,'b');return b.str()==S(1,'a');)
IO(istream.getline.buffer,In s{S(abc)};T x[4]{};s.getline(x,4);return S(x)==abc;)
IO(istream.getline.delimiter,In s{S(abc)};T x[4]{};s.getline(x,4,'b');return S(x)==S(1,'a')&&s.peek()=='c';)
IO(istream.ignore.count,In s{S(abc)};s.ignore(2);return s.peek()=='c';)
IO(istream.ignore.delimiter,In s{S(abc)};s.ignore(3,'a');return s.peek()=='b';)
IO(istream.peek.no_advance,In s{S(abc)};return s.peek()=='a'&&s.get()=='a';)
IO(istream.read.full,In s{S(abc)};T x[4]{};s.read(x,3);return S(x)==abc;)
IO(istream.read.partial,In s{S(abc)};T x[4]{};s.read(x,4);return s.fail()&&s.gcount()==3;)
IO(istream.readsome.available,In s{S(abc)};T x[4]{};return s.readsome(x,3)==3&&S(x)==abc;)
IO(istream.putback.same,In s{S(abc)};s.get();s.putback('a');return s.get()=='a';)
IO(istream.unget.first,In s{S(abc)};s.get();s.unget();return s.get()=='a';)
IO(istream.sync.success,In s;return s.sync()==0;)
IO(istream.tellg.second,In s{S(abc)};s.get();return s.tellg()==streampos(1);)
IO(istream.seekg.pos,In s{S(abc)};s.seekg(1);return s.get()=='b';)
IO(istream.seekg.offset,In s{S(abc)};s.seekg(-1,ios::end);return s.get()=='c';)
IO(istream.extract.streambuf,In s{S(abc)};B b;s>>&b;return b.str()==abc;)
IO(istream.extract.char,In s{S(abc)};T x{};s>>x;return x=='a';)
IO(istream.extract.array,In s{S(abc)};T x[4]{};s>>x;return S(x)==abc;)
IO(istream.extract.rvalue,T x{};In{S(abc)}>>x;return x=='a';)
IO(ostream.sentry.initial,Out s;typename Out::sentry check(s);return bool(check);)
IO(ostream.put.first,Out s;s.put('a');return s.str()==S(1,'a');)
IO(ostream.write.full,Out s;s.write(abc,3);return s.str()==abc;)
IO(ostream.flush.success,Out s;s.flush();return s.good();)
IO(ostream.tellp.after_write,Out s;s<<abc;return s.tellp()==streampos(3);)
IO(ostream.seekp.pos,Out s;s<<abc;s.seekp(1);s.put('x');return s.str()[1]=='x';)
IO(ostream.seekp.offset,Out s;s<<abc;s.seekp(-1,ios::end);s.put('x');return s.str()[2]=='x';)
IO(ostream.insert.streambuf,B b{S(abc)};Out s;s<<&b;return s.str()==abc;)
IO(ostream.insert.char,Out s;s<<T('a');return s.str()==S(1,'a');)
IO(ostream.insert.pointer,Out s;s<<abc;return s.str()==abc;)
IO(ostream.insert.rvalue,return (Out{}<<abc).str()==abc;)
IO(ostream.insert.nullptr,Out s;s<<nullptr;return !s.str().empty();)
IO(ostream.pointer_roundtrip,int n=0;Both s;s<<static_cast<void*>(&n);void* p=nullptr;s>>p;return p==&n;)
#define STREAM_NUM(name,kind) \
 IO(istream.extract.name,In s{S(digits)};kind n{};s>>n;return n==42;) \
 IO(ostream.insert.name,Out s;s<<static_cast<kind>(42);return s.str()==digits;)
STREAM_NUM(short,short)
STREAM_NUM(ushort,unsigned short)
STREAM_NUM(int,int)
STREAM_NUM(uint,unsigned)
STREAM_NUM(long,long)
STREAM_NUM(ulong,unsigned long)
STREAM_NUM(llong,long long)
STREAM_NUM(ullong,unsigned long long)
STREAM_NUM(float,float)
STREAM_NUM(double,double)
STREAM_NUM(long_double,long double)
#undef STREAM_NUM
IO(istream.extract.bool,In s{S(1,'1')};bool b=false;s>>b;return b;)
IO(ostream.insert.bool,Out s;s<<true;return s.str()==S(1,'1');)
// Formatting flags are tested separately from the rendered text.
#define FLAG_PAIR(on,off,flag) \
 IO(manip.on.enable,Out s;s<<on;return (s.flags()&ios::flag)!=0;) \
 IO(manip.off.disable,Out s;s<<on<<off;return !(s.flags()&ios::flag);)
FLAG_PAIR(boolalpha,noboolalpha,boolalpha)
FLAG_PAIR(showbase,noshowbase,showbase)
FLAG_PAIR(showpoint,noshowpoint,showpoint)
FLAG_PAIR(showpos,noshowpos,showpos)
FLAG_PAIR(skipws,noskipws,skipws)
FLAG_PAIR(unitbuf,nounitbuf,unitbuf)
FLAG_PAIR(uppercase,nouppercase,uppercase)
#undef FLAG_PAIR
#define FORMAT_FLAG(fn,mask,expected) IO(manip.fn.flag,Out s;s<<fn;return (s.flags()&ios::mask)==(expected);)
FORMAT_FLAG(left,adjustfield,ios::left)
FORMAT_FLAG(right,adjustfield,ios::right)
FORMAT_FLAG(internal,adjustfield,ios::internal)
FORMAT_FLAG(dec,basefield,ios::dec)
FORMAT_FLAG(hex,basefield,ios::hex)
FORMAT_FLAG(oct,basefield,ios::oct)
FORMAT_FLAG(fixed,floatfield,ios::fixed)
FORMAT_FLAG(scientific,floatfield,ios::scientific)
FORMAT_FLAG(hexfloat,floatfield,ios::fixed|ios::scientific)
FORMAT_FLAG(defaultfloat,floatfield,ios::fmtflags(0))
#undef FORMAT_FLAG
IO(manip.endl.newline,Out s;s<<endl;return s.str()==S(1,'\n');)
IO(manip.ends.terminator,Out s;s<<ends;return s.str()==S(1,0);)
IO(manip.flush.success,Out s;s<<flush;return s.good();)
IO(manip.ws.skip,In s{S(2,' ')+abc};s>>ws;return s.peek()=='a';)
IO(iomanip.resetiosflags.decimal,Out s;s<<resetiosflags(ios::dec);return !(s.flags()&ios::dec);)
IO(iomanip.setiosflags.showpos,Out s;s<<setiosflags(ios::showpos);return (s.flags()&ios::showpos)!=0;)
IO(iomanip.setbase.hex,Out s;s<<setbase(16)<<66;return s.str()==digits;)
IO(iomanip.setfill.pad,Out s;s<<setfill(T('*'))<<setw(3)<<42;return s.str()==S(1,'*')+digits;)
IO(iomanip.setprecision.round,Out s;s<<fixed<<setprecision(0)<<42.2;return s.str()==digits;)
IO(iomanip.setw.limit,In s{S(abc)};S v;s>>setw(1)>>v;return v==S(1,'a');)
IO(iomanip.quoted.pointer,Out s;s<<quoted(abc);return s.str()==S(1,'"')+abc+T('"');)
IO(iomanip.quoted.view,Out s;s<<quoted(V(abc));return s.str()==S(1,'"')+abc+T('"');)
IO(iomanip.quoted.roundtrip,Both s;S v{T('a'),T('"'),T(' '),T('b')};s<<quoted(v);S read;s>>quoted(read);return read==v;)
IO(iomanip.put_time.year,Out s;tm t{};t.tm_year=124;T fmt[]{'%','Y',0};s<<put_time(&t,fmt);return s.str()==S({'2','0','2','4'});)
IO(iomanip.get_time.year,In s{S({'2','0','2','4'})};tm t{};T fmt[]{'%','Y',0};s>>get_time(&t,fmt);return !s.fail()&&t.tm_year==124;)
IO(iomanip.put_money.units,Out s;s.imbue(locale::classic());s<<put_money(42.L);return !s.fail();)
IO(iomanip.put_money.string,Out s;s.imbue(locale::classic());S value(digits);s<<put_money(value);return !s.fail();)
IO(iomanip.get_money.units,In s{S(digits)};s.imbue(locale::classic());long double x=0;s>>get_money(x);return !s.fail()&&x==42;)
IO(iomanip.get_money.string,In s{S(digits)};s.imbue(locale::classic());S x;s>>get_money(x);return !s.fail()&&x==digits;)
#define STRING_STREAM(type,cls) \
 IO(type.ctor.empty,cls s;return s.str().empty();) \
 IO(type.ctor.string,const S x(abc);cls s(x);return s.str()==abc;) \
 IO(type.ctor.move_string,cls s{S(abc)};return s.str()==abc;) \
 IO(type.ctor.move_stream,cls a{S(abc)},b(std::move(a));return b.str()==abc;) \
 IO(type.assign.move,cls a{S(abc)},b;b=std::move(a);return b.str()==abc;) \
 IO(type.swap.member,cls a{S(abc)},b;b.swap(a);return b.str()==abc;) \
 IO(type.swap.free,cls a{S(abc)},b;std::swap(a,b);return b.str()==abc;) \
 IO(type.str.set,cls s;const S x(abc);s.str(x);return s.str()==abc;) \
 IO(type.str.move,cls s;s.str(S(abc));return std::move(s).str()==abc;) \
 IO(type.str.alloc,cls s{S(abc)};return s.str(allocator<T>{})==abc;) \
 IO(type.view.range,cls s{S(abc)};return s.view()==abc;)
STRING_STREAM(stringbuf,B)
STRING_STREAM(istringstream,In)
STRING_STREAM(ostringstream,Out)
STRING_STREAM(stringstream,Both)
#undef STRING_STREAM
IO(stringbuf.get_allocator.default_allocator,B b;return b.get_allocator()==allocator<T>{};)
IO(istringstream.rdbuf.first,In s{S(abc)};return s.rdbuf()->sgetc()=='a';)
IO(ostringstream.rdbuf.write,Out s;s.rdbuf()->sputc('a');return s.str()==S(1,'a');)
IO(stringstream.rdbuf.read,Both s{S(abc)};return s.rdbuf()->sgetc()=='a';)
#define FILE_STREAM(type,cls,mode) \
 IO(type.ctor.default_closed,cls<T> s;return !s.is_open();) \
 IO(type.ctor.path,Scratch tmp;cls<T> s(tmp.file,mode);return s.is_open();) \
 IO(type.ctor.pointer,Scratch tmp;cls<T> s(tmp.file.c_str(),mode);return s.is_open();) \
 IO(type.ctor.string,Scratch tmp;cls<T> s(tmp.file.string(),mode);return s.is_open();) \
 IO(type.ctor.move,Scratch tmp;cls<T> a(tmp.file,mode),b(std::move(a));return b.is_open()&&!a.is_open();) \
 IO(type.assign.move,Scratch tmp;cls<T> a(tmp.file,mode),b;b=std::move(a);return b.is_open()&&!a.is_open();) \
 IO(type.swap.member,Scratch tmp;cls<T> a(tmp.file,mode),b;a.swap(b);return b.is_open()&&!a.is_open();) \
 IO(type.swap.free,Scratch tmp;cls<T> a(tmp.file,mode),b;std::swap(a,b);return b.is_open()&&!a.is_open();) \
 IO(type.open.path,Scratch tmp;cls<T> s;s.open(tmp.file,mode);return s.is_open();) \
 IO(type.open.pointer,Scratch tmp;cls<T> s;s.open(tmp.file.c_str(),mode);return s.is_open();) \
 IO(type.open.string,Scratch tmp;cls<T> s;s.open(tmp.file.string(),mode);return s.is_open();) \
 IO(type.open.already_open,Scratch tmp;cls<T> s(tmp.file,mode);s.open(tmp.file,mode);return s.fail();) \
 IO(type.close.open_file,Scratch tmp;cls<T> s(tmp.file,mode);s.close();return !s.is_open()&&!s.fail();) \
 IO(type.close.closed,cls<T> s;s.close();return s.fail();) \
 IO(type.rdbuf.open,Scratch tmp;cls<T> s(tmp.file,mode);return s.rdbuf()->is_open();)
FILE_STREAM(ifstream,basic_ifstream,ios::in)
FILE_STREAM(ofstream,basic_ofstream,ios::out)
FILE_STREAM(fstream,basic_fstream,ios::in|ios::out)
#undef FILE_STREAM
IO(ifstream.read.contents,Scratch tmp;basic_ifstream<T> s(tmp.file);S v;s>>v;return v==abc;)
IO(ifstream.open.missing,Scratch tmp;basic_ifstream<T> s(tmp.other);return s.fail()&&!s.is_open();)
IO(ofstream.write.contents,Scratch tmp;{basic_ofstream<T> s(tmp.other);s<<abc;}string v;ifstream(tmp.other)>>v;return v=="abc";)
IO(fstream.read_write.contents,Scratch tmp;basic_fstream<T> s(tmp.file);s.seekp(1);s.put('x');s.seekg(0);S v;s>>v;return v==S({'a','x','c'});)
IO(filebuf.ctor.empty,basic_filebuf<T> b;return !b.is_open();)
IO(filebuf.open.path,Scratch tmp;basic_filebuf<T> b;return b.open(tmp.file,ios::in)==&b;)
IO(filebuf.open.string,Scratch tmp;basic_filebuf<T> b;return b.open(tmp.file.string(),ios::in)==&b;)
IO(filebuf.open.pointer,Scratch tmp;basic_filebuf<T> b;return b.open(tmp.file.c_str(),ios::in)==&b;)
IO(filebuf.open.missing,Scratch tmp;basic_filebuf<T> b;return !b.open(tmp.other,ios::in);)
IO(filebuf.close.open_file,Scratch tmp;basic_filebuf<T> b;b.open(tmp.file,ios::in);return b.close()==&b;)
IO(filebuf.close.closed,basic_filebuf<T> b;return b.close()==nullptr;)
IO(filebuf.swap.member,Scratch tmp;basic_filebuf<T> a,b;a.open(tmp.file,ios::in);a.swap(b);return b.sgetc()=='a';)
IO(filebuf.swap.free,Scratch tmp;basic_filebuf<T> a,b;a.open(tmp.file,ios::in);std::swap(a,b);return b.sgetc()=='a';)
IO(filebuf.ctor.move,Scratch tmp;basic_filebuf<T> a;a.open(tmp.file,ios::in);basic_filebuf<T> b(std::move(a));return b.sgetc()=='a';)
IO(filebuf.assign.move,Scratch tmp;basic_filebuf<T> a,b;a.open(tmp.file,ios::in);b=std::move(a);return b.sgetc()=='a';)

EXPECT(locale.ctor.default_locale,locale{}==locale::classic())
EXPECT(locale.ctor.name,locale("C")==locale::classic())
EXPECT(locale.ctor.string,locale(string("C"))==locale::classic())
EXPECT(locale.ctor.category,locale(locale{},"C",locale::numeric)==locale::classic())
EXPECT(locale.ctor.category_string,locale(locale{},string("C"),locale::numeric)==locale::classic())
EXPECT(locale.ctor.compose,locale(locale{},locale::classic(),locale::numeric)==locale::classic())
PROBE(locale.ctor.invalid,try{locale invalid("ic_invalid_locale_987");}catch(const runtime_error&){return true;}return false;)
PROBE(locale.ctor.facet,struct P:numpunct<char>{char do_decimal_point() const override{return '!';}};locale l(locale::classic(),new P);return use_facet<numpunct<char>>(l).decimal_point()=='!';)
PROBE(locale.combine.numeric,struct P:numpunct<char>{char do_decimal_point() const override{return '!';}};locale other(locale::classic(),new P);locale l=locale::classic().combine<numpunct<char>>(other);return use_facet<numpunct<char>>(l).decimal_point()=='!';)
PROBE(locale.assign.copy,locale l;l=locale::classic();return l.name()=="C";)
EXPECT(locale.name.classic,locale::classic().name()=="C")
PROBE(locale.global.restore,locale old=locale::global(locale::classic());bool ok=locale{}==locale::classic();locale::global(old);return ok;)
IO(locale.compare.ascending,return locale::classic()(S(1,'a'),S(1,'b'));)
IO(locale.has_facet.ctype,return has_facet<ctype<T>>(locale::classic());)
IO(locale.use_facet.ctype,return use_facet<ctype<T>>(locale::classic()).is(ctype_base::alpha,T('a'));)
IO(locale.ctype.is_range,ctype_base::mask masks[3]{};auto& f=use_facet<ctype<T>>(locale::classic());f.is(abc,abc+3,masks);return (masks[1]&ctype_base::alpha)!=0;)
IO(locale.ctype.scan_is,auto& f=use_facet<ctype<T>>(locale::classic());return f.scan_is(ctype_base::alpha,abc,abc+3)==abc;)
IO(locale.ctype.scan_not,auto& f=use_facet<ctype<T>>(locale::classic());return f.scan_not(ctype_base::alpha,abc,abc+3)==abc+3;)
IO(locale.ctype.toupper,return use_facet<ctype<T>>(locale::classic()).toupper('a')=='A';)
IO(locale.ctype.tolower,return use_facet<ctype<T>>(locale::classic()).tolower('A')=='a';)
IO(locale.ctype.toupper_range,S v(abc);use_facet<ctype<T>>(locale::classic()).toupper(v.data(),v.data()+3);return v[2]=='C';)
IO(locale.ctype.tolower_range,S v(3,'A');use_facet<ctype<T>>(locale::classic()).tolower(v.data(),v.data()+3);return v==S(3,'a');)
IO(locale.ctype.widen,return use_facet<ctype<T>>(locale::classic()).widen('a')=='a';)
IO(locale.ctype.narrow,return use_facet<ctype<T>>(locale::classic()).narrow('a','?')=='a';)
IO(locale.ctype.widen_range,T v[3]{};const char a[]="abc";use_facet<ctype<T>>(locale::classic()).widen(a,a+3,v);return S(v,3)==abc;)
IO(locale.ctype.narrow_range,char v[3]{};use_facet<ctype<T>>(locale::classic()).narrow(abc,abc+3,'?',v);return string(v,3)=="abc";)
EXPECT(locale.ctype.classic_table,(ctype<char>::classic_table()['a']&ctype_base::alpha)!=0)
EXPECT(locale.ctype.table,(use_facet<ctype<char>>(locale::classic()).table()['A']&ctype_base::upper)!=0)
#define CLASSIFY(fn,ch) IO(locale.fn.classic,return std::fn(T(ch),locale::classic());)
CLASSIFY(isspace,' ')
CLASSIFY(isblank,' ')
CLASSIFY(isprint,'a')
CLASSIFY(iscntrl,'\n')
CLASSIFY(isupper,'A')
CLASSIFY(islower,'a')
CLASSIFY(isalpha,'a')
CLASSIFY(isdigit,'3')
CLASSIFY(ispunct,'!')
CLASSIFY(isxdigit,'f')
CLASSIFY(isalnum,'7')
CLASSIFY(isgraph,'!')
#undef CLASSIFY
IO(locale.toupper.ascii,return std::toupper(T('a'),locale::classic())=='A';)
IO(locale.tolower.ascii,return std::tolower(T('A'),locale::classic())=='a';)
IO(locale.collate.compare,auto& f=use_facet<collate<T>>(locale::classic());return f.compare(abc,abc+1,abc+1,abc+2)<0;)
IO(locale.collate.transform,auto& f=use_facet<collate<T>>(locale::classic());auto x=f.transform(abc,abc+1);auto y=f.transform(abc+1,abc+2);return x<y;)
IO(locale.collate.hash,auto& f=use_facet<collate<T>>(locale::classic());S s(abc);return f.hash(abc,abc+3)==f.hash(s.data(),s.data()+3);)
IO(locale.numpunct.decimal_point,return use_facet<numpunct<T>>(locale::classic()).decimal_point()=='.';)
IO(locale.numpunct.thousands_sep,return use_facet<numpunct<T>>(locale::classic()).thousands_sep()==',';)
IO(locale.numpunct.grouping,return use_facet<numpunct<T>>(locale::classic()).grouping().empty();)
IO(locale.numpunct.truename,return use_facet<numpunct<T>>(locale::classic()).truename()==S({'t','r','u','e'});)
IO(locale.numpunct.falsename,return use_facet<numpunct<T>>(locale::classic()).falsename()==S({'f','a','l','s','e'});)
#define MONETARY(flag) \
 IO(locale.moneypunct.flag.grouping,return use_facet<moneypunct<T,flag>>(locale::classic()).grouping().empty();) \
 IO(locale.moneypunct.flag.curr_symbol,return use_facet<moneypunct<T,flag>>(locale::classic()).curr_symbol().empty();) \
 IO(locale.moneypunct.flag.positive_sign,return use_facet<moneypunct<T,flag>>(locale::classic()).positive_sign().empty();) \
 IO(locale.moneypunct.flag.negative_sign,auto sign=use_facet<moneypunct<T,flag>>(locale::classic()).negative_sign();return sign.empty()||sign==S(1,T(45));) \
 IO(locale.moneypunct.flag.frac_digits,return use_facet<moneypunct<T,flag>>(locale::classic()).frac_digits()==0;) \
 IO(locale.moneypunct.flag.pos_format,auto p=use_facet<moneypunct<T,flag>>(locale::classic()).pos_format();return count(begin(p.field),end(p.field),money_base::value)==1;) \
 IO(locale.moneypunct.flag.neg_format,auto p=use_facet<moneypunct<T,flag>>(locale::classic()).neg_format();return count(begin(p.field),end(p.field),money_base::value)==1;)
MONETARY(true)
MONETARY(false)
#undef MONETARY
IO(locale.time_get.date_order,auto order=use_facet<time_get<T>>(locale::classic()).date_order();return order>=time_base::no_order&&order<=time_base::ydm;)
IO(locale.time_get.get_year,In in{S({'2','0','2','4'})};tm t{};ios::iostate err{};use_facet<time_get<T>>(locale::classic()).get_year(in,{},in,err,&t);return t.tm_year==124;)
IO(locale.time_get.get_time,In in{S({'1','2',':','3','4',':','5','6'})};tm t{};ios::iostate err{};use_facet<time_get<T>>(locale::classic()).get_time(in,{},in,err,&t);return t.tm_hour==12&&t.tm_min==34&&t.tm_sec==56;)
IO(locale.time_get.get_weekday,In in{S({'M','o','n'})};tm t{};ios::iostate err{};use_facet<time_get<T>>(locale::classic()).get_weekday(in,{},in,err,&t);return t.tm_wday==1;)
IO(locale.time_get.get_monthname,In in{S({'M','a','r'})};tm t{};ios::iostate err{};use_facet<time_get<T>>(locale::classic()).get_monthname(in,{},in,err,&t);return t.tm_mon==2;)
IO(locale.time_get.get,In in{S({'2','0','2','4'})};tm t{};ios::iostate err{};use_facet<time_get<T>>(locale::classic()).get(in,{},in,err,&t,'Y');return t.tm_year==124;)
IO(locale.time_put.put,Out s;tm t{};t.tm_year=124;use_facet<time_put<T>>(locale::classic()).put(s,s,' ',&t,'Y');return s.str()==S({'2','0','2','4'});)
IO(locale.messages.missing,auto& m=use_facet<messages<T>>(locale::classic());auto id=m.open("ic_missing_catalog_987",locale::classic());if(id<0)return true;auto value=m.get(id,1,1,S(abc));m.close(id);return value==abc;)
IO(locale.codecvt.encoding,return use_facet<codecvt<T,char,mbstate_t>>(locale::classic()).encoding()==1;)
IO(locale.codecvt.always_noconv,return use_facet<codecvt<T,char,mbstate_t>>(locale::classic()).always_noconv()==is_same_v<T,char>;)
IO(locale.codecvt.max_length,return use_facet<codecvt<T,char,mbstate_t>>(locale::classic()).max_length()>=1;)
IO(locale.codecvt.length,mbstate_t st{};char src[]="abc";return use_facet<codecvt<T,char,mbstate_t>>(locale::classic()).length(st,src,src+3,2)==2;)
IO(locale.codecvt.in,mbstate_t st{};char src[]="abc";const char* next=nullptr;T out[4]{},*end=nullptr;auto rc=use_facet<codecvt<T,char,mbstate_t>>(locale::classic()).in(st,src,src+3,next,out,out+3,end);return is_same_v<T,char>?rc==codecvt_base::noconv:rc==codecvt_base::ok&&S(out)==abc;)
IO(locale.codecvt.out,mbstate_t st{};const T* next=nullptr;char out[4]{},*end=nullptr;auto rc=use_facet<codecvt<T,char,mbstate_t>>(locale::classic()).out(st,abc,abc+3,next,out,out+3,end);return is_same_v<T,char>?rc==codecvt_base::noconv:rc==codecvt_base::ok&&string(out)=="abc";)
IO(locale.codecvt.unshift,mbstate_t st{};char out[4]{},*end=nullptr;auto rc=use_facet<codecvt<T,char,mbstate_t>>(locale::classic()).unshift(st,out,out+3,end);return rc==codecvt_base::noconv||rc==codecvt_base::ok;)

// Deliberately use a different allocator type for the source string. This
// prevents the ordinary basic_string overload from masking SAlloc overloads.
#define STREAM_ALLOC(type,cls,mode) \
 IO(type.ctor.mode,cls s(mode);return s.str().empty();) \
 IO(type.ctor.mode_allocator,cls s(mode,allocator<T>{});return s.str().empty();) \
 IO(type.ctor.pmr_string,const pmr::basic_string<T> src(abc);cls s(src);return s.str()==abc;) \
 IO(type.ctor.pmr_allocator,const pmr::basic_string<T> src(abc);cls s(src,allocator<T>{});return s.str()==abc;) \
 IO(type.ctor.pmr_mode_allocator,const pmr::basic_string<T> src(abc);cls s(src,mode,allocator<T>{});return s.str()==abc;) \
 IO(type.str.set_pmr,const pmr::basic_string<T> src(abc);cls s;s.str(src);return s.str()==abc;) \
 IO(type.str.get_pmr,cls s{S(abc)};pmr::monotonic_buffer_resource r;auto x=s.str(pmr::polymorphic_allocator<T>{&r});return x==abc&&x.get_allocator().resource()==&r;)
STREAM_ALLOC(istringstream,In,ios::in)
STREAM_ALLOC(ostringstream,Out,ios::out)
STREAM_ALLOC(stringstream,Both,ios::in|ios::out)
STREAM_ALLOC(stringbuf,B,ios::in|ios::out)
#undef STREAM_ALLOC
IO(stringbuf.ctor.allocator,B b(allocator<T>{});return b.str().empty();)
IO(stringbuf.ctor.move_allocator,B src{S(abc)};B dest(std::move(src),allocator<T>{});return dest.str()==abc;)
IO(istream.ctor.null,basic_istream<T> s(nullptr);return s.bad();)
IO(ostream.ctor.null,basic_ostream<T> s(nullptr);return s.bad();)
IO(iostream.ctor.streambuf,B b{S(abc)};basic_iostream<T> s(&b);return s.get()=='a';)
IO(istream.sentry.eof,In s;typename In::sentry sentry(s);return !sentry&&s.fail();)
IO(ostream.sentry.failed,Out s;s.setstate(ios::badbit);typename Out::sentry sentry(s);return !sentry;)
IO(ios.register_callback.copyfmt,Out src,dst;int n=ios_base::xalloc();src.register_callback([](ios_base::event e,ios_base& b,int n){if(e==ios_base::copyfmt_event)b.iword(n)=1;},n);dst.copyfmt(src);return dst.iword(n)==1;)
IO(ios.register_callback.erase,int n=ios_base::xalloc();bool called=false;{Out s;s.pword(n)=&called;s.register_callback([](ios_base::event e,ios_base& b,int n){if(e==ios_base::erase_event)*static_cast<bool*>(b.pword(n))=true;},n);}return called;)
IO(ios.clear.null_buffer,basic_ios<T> s(nullptr);s.clear();return s.bad();)
IO(ios.rdbuf.null,In s;basic_ios<T>& base=s;base.rdbuf(nullptr);return base.bad();)
IO(ios.copyfmt.self,Out s;s.precision(3);s.copyfmt(s);return s.precision()==3;)
IO(ios.copyfmt.fill,Out a,b;a.fill(T('*'));b.copyfmt(a);return b.fill()=='*';)
IO(ios.tie.old_value,Out a,b;In s;s.tie(&a);return s.tie(&b)==&a;)
IO(istream.extract.invalid_integer,In s{S(abc)};int v=7;s>>v;return s.fail()&&v==0;)
IO(istream.extract.overflow_signed,In s{S(60,'9')};int v{};s>>v;return s.fail()&&v==numeric_limits<int>::max();)
IO(istream.extract.underflow_signed,In s{S(1,'-')+S(60,'9')};int v{};s>>v;return s.fail()&&v==numeric_limits<int>::min();)
IO(istream.extract.bool_invalid,In s{S(1,'2')};bool v=false;s>>v;return s.fail()&&v;)
IO(istream.extract.width_reset,In s{S(abc)};S v;s.width(1);s>>v;return v==S(1,'a')&&s.width()==0;)
IO(istream.getline.truncation,In s{S(abc)};T dest[2]{};s.getline(dest,2);return s.fail()&&s.gcount()==1&&dest[0]=='a'&&dest[1]==0;)
IO(ostream.insert.width_reset,Out s;s.width(3);s<<42;return s.width()==0&&s.str()==S(1,' ')+digits;)
IO(ostream.insert.empty_streambuf,B b;Out s;s<<&b;return s.fail();)
IO(istream.extract.null_streambuf,In s{S(abc)};s>>static_cast<basic_streambuf<T>*>(nullptr);return s.fail();)
IO(ostream.insert.null_streambuf,Out s;s<<static_cast<basic_streambuf<T>*>(nullptr);return s.bad();)
#define BYTE_STREAM(tag,byte_type) \
 PROBE(io.char.istream.extract.tag,istringstream s("abc");byte_type b{};s>>b;return b=='a';) \
 PROBE(io.char.istream.extract.tag.array,istringstream s("abc");byte_type b[4]{};s>>b;return b[0]=='a'&&b[2]=='c'&&b[3]==0;) \
 PROBE(io.char.ostream.insert.tag,ostringstream s;s<<static_cast<byte_type>('a');return s.str()=="a";) \
 PROBE(io.char.ostream.insert.tag.array,ostringstream s;const byte_type b[]{'a','b',0};s<<b;return s.str()=="ab";)
BYTE_STREAM(signed_char,signed char)
BYTE_STREAM(unsigned_char,unsigned char)
#undef BYTE_STREAM
PROBE(io.wchar_t.ostream.insert.char_narrow,wostringstream s;s<<'a';return s.str()==L"a";)
PROBE(io.wchar_t.ostream.insert.narrow_pointer,wostringstream s;s<<"abc";return s.str()==L"abc";)

// Access the protected halves of the get and put areas in an isolated
// derived buffer. Pointers always remain inside the owning local array.
#define BUFFER(id,...) IO(streambuf.id, \
 struct Buffer final:basic_streambuf<T>{ \
   using Base=basic_streambuf<T>; \
   using Base::setg; using Base::setp; using Base::gbump; using Base::pbump; \
   using Base::eback; using Base::gptr; using Base::egptr; \
   using Base::pbase; using Base::pptr; using Base::epptr; using Base::swap; \
 }; T data[3]={'a','b','c'}; Buffer b; __VA_ARGS__)
BUFFER(setg.read,b.setg(data,data+1,data+3);return b.sgetc()=='b';)
BUFFER(eback.first,b.setg(data,data+1,data+3);return b.eback()==data;)
BUFFER(gptr.second,b.setg(data,data+1,data+3);return b.gptr()==data+1;)
BUFFER(egptr.last,b.setg(data,data+1,data+3);return b.egptr()==data+3;)
BUFFER(gbump.forward,b.setg(data,data,data+3);b.gbump(2);return b.sgetc()=='c';)
BUFFER(gbump.backward,b.setg(data,data+2,data+3);b.gbump(-2);return b.sgetc()=='a';)
BUFFER(setp.write,b.setp(data,data+3);b.sputc('x');return data[0]=='x';)
BUFFER(pbase.first,b.setp(data,data+3);return b.pbase()==data;)
BUFFER(pptr.second,b.setp(data,data+3);b.sputc('x');return b.pptr()==data+1;)
BUFFER(epptr.last,b.setp(data,data+3);return b.epptr()==data+3;)
BUFFER(pbump.forward,b.setp(data,data+3);b.pbump(2);b.sputc('z');return data[2]=='z';)
BUFFER(pbump.backward,b.setp(data,data+3);b.pbump(2);b.pbump(-1);b.sputc('z');return data[1]=='z';)
BUFFER(copy_ctor.pointers,b.setg(data,data+1,data+3);Buffer copy(b);return copy.gptr()==data+1;)
BUFFER(copy_assign.pointers,b.setg(data,data+1,data+3);Buffer copy;copy=b;return copy.gptr()==data+1;)
BUFFER(swap.pointers,b.setg(data,data+1,data+3);Buffer other;b.swap(other);return other.gptr()==data+1&&b.gptr()==nullptr;)
BUFFER(overflow.default_full,b.setp(data,data);return b.sputc('z')==Traits::eof();)
BUFFER(underflow.default_empty,b.setg(data,data,data);return b.sgetc()==Traits::eof();)
BUFFER(uflow.default_empty,b.setg(data,data,data);return b.sbumpc()==Traits::eof();)
BUFFER(pbackfail.default_first,b.setg(data,data,data+3);return b.sungetc()==Traits::eof();)
BUFFER(showmanyc.default_empty,b.setg(data,data,data);return b.in_avail()==0;)
BUFFER(xsputn.partial,b.setp(data,data+2);return b.sputn(digits,2)==2&&data[1]=='2';)
BUFFER(xsgetn.partial,b.setg(data,data,data+2);T dest[3]{};return b.sgetn(dest,3)==2&&dest[1]=='b';)
#undef BUFFER

// Exercise the numeric facets directly, including those overloads where
// formatted extraction uses an intermediate long.
#define GET_NUMBER(kind,ty) \
 IO(locale.num_get.kind,In s{S(digits)};ios::iostate err{};ty v{}; \
   use_facet<num_get<T>>(locale::classic()).get(s,{},s,err,v);return !(err&ios::failbit)&&v==42;)
GET_NUMBER(unsigned_short,unsigned short)
GET_NUMBER(unsigned_int,unsigned int)
GET_NUMBER(long,long)
GET_NUMBER(unsigned_long,unsigned long)
GET_NUMBER(long_long,long long)
GET_NUMBER(unsigned_long_long,unsigned long long)
GET_NUMBER(float,float)
GET_NUMBER(double,double)
GET_NUMBER(long_double,long double)
#undef GET_NUMBER
IO(locale.num_get.bool,In s{S(1,'1')};ios::iostate err{};bool v=false;use_facet<num_get<T>>(locale::classic()).get(s,{},s,err,v);return !(err&ios::failbit)&&v;)
IO(locale.num_get.pointer,int x=7;Both s;s<<static_cast<void*>(&x);ios::iostate err{};void* p=nullptr;use_facet<num_get<T>>(locale::classic()).get(s,{},s,err,p);return !(err&ios::failbit)&&p==&x;)
#define PUT_NUMBER(kind,ty) \
 IO(locale.num_put.kind,Out s;auto p=use_facet<num_put<T>>(locale::classic()).put(s,s,T(' '),static_cast<ty>(42));return !p.failed()&&s.str()==digits;)
PUT_NUMBER(long,long)
PUT_NUMBER(unsigned_long,unsigned long)
PUT_NUMBER(long_long,long long)
PUT_NUMBER(unsigned_long_long,unsigned long long)
PUT_NUMBER(double,double)
PUT_NUMBER(long_double,long double)
#undef PUT_NUMBER
IO(locale.num_put.bool,Out s;use_facet<num_put<T>>(locale::classic()).put(s,s,T(' '),true);return s.str()==S(1,'1');)
IO(locale.num_put.pointer,int x=7;Both s;use_facet<num_put<T>>(locale::classic()).put(s,s,T(' '),static_cast<const void*>(&x));void* v=nullptr;s>>v;return v==&x;)
IO(locale.money_get.units,In s{S(digits)};ios::iostate err{};long double v=0;use_facet<money_get<T>>(locale::classic()).get(s,{},false,s,err,v);return !(err&ios::failbit)&&v==42;)
IO(locale.money_get.string,In s{S(digits)};ios::iostate err{};S v;use_facet<money_get<T>>(locale::classic()).get(s,{},false,s,err,v);return !(err&ios::failbit)&&v==digits;)
IO(locale.money_put.units,Out s;auto p=use_facet<money_put<T>>(locale::classic()).put(s,false,s,T(' '),42.L);return !p.failed()&&s.str()==digits;)
IO(locale.money_put.string,Out s;auto p=use_facet<money_put<T>>(locale::classic()).put(s,false,s,T(' '),S(digits));return !p.failed()&&s.str()==digits;)
IO(locale.time_get.range,In in{S({'2','0','2','4'})};T fmt[]{'%','Y'};tm t{};ios::iostate err{};use_facet<time_get<T>>(locale::classic()).get(in,{},in,err,&t,fmt,fmt+2);return t.tm_year==124;)
IO(locale.time_put.range,Out s;T fmt[]{'%','Y'};tm t{};t.tm_year=124;use_facet<time_put<T>>(locale::classic()).put(s,s,' ',&t,fmt,fmt+2);return s.str()==S({'2','0','2','4'});)
IO(locale.time_get.get_date,In s{S({'0','3','/','1','5','/','2','4'})};tm t{};ios::iostate err{};use_facet<time_get<T>>(locale::classic()).get_date(s,{},s,err,&t);return t.tm_mon==2&&t.tm_mday==15;)

// The named C locale is required and does not depend on installed regional
// locales. The locale object owns each dynamically installed facet.
#define NAMED_FACET(kind) \
 IO(locale.kind.byname_pointer,locale loc(locale::classic(),new kind##_byname<T>("C"));return has_facet<kind<T>>(loc) && &use_facet<kind<T>>(loc)!=&use_facet<kind<T>>(locale::classic());) \
 IO(locale.kind.byname_string,locale loc(locale::classic(),new kind##_byname<T>(string("C")));return has_facet<kind<T>>(loc) && &use_facet<kind<T>>(loc)!=&use_facet<kind<T>>(locale::classic());)
NAMED_FACET(ctype)
NAMED_FACET(numpunct)
NAMED_FACET(collate)
NAMED_FACET(moneypunct)
NAMED_FACET(time_get)
IO(locale.time_put.byname_pointer,locale loc(locale::classic(),new time_put_byname<T>("C"));return &use_facet<time_put<T>>(loc)!=&use_facet<time_put<T>>(locale::classic());)
#define TIME_PUT_STRING(Char) STREAM_PROBE(Char,locale.time_put.byname_string,locale loc(locale::classic(),new time_put_byname<T>(string("C")));return &use_facet<time_put<T>>(loc)!=&use_facet<time_put<T>>(locale::classic());)
#ifdef IC_LINK_TIME_PUT_CHAR
TIME_PUT_STRING(char)
#else
UNSUPPORTED(io.char.locale.time_put.byname_string)
#endif
#ifdef IC_LINK_TIME_PUT_WCHAR
TIME_PUT_STRING(wchar_t)
#else
UNSUPPORTED(io.wchar_t.locale.time_put.byname_string)
#endif
#undef TIME_PUT_STRING
NAMED_FACET(messages)
#undef NAMED_FACET
IO(locale.codecvt.byname_pointer,locale loc(locale::classic(),new codecvt_byname<T,char,mbstate_t>("C"));return use_facet<codecvt<T,char,mbstate_t>>(loc).max_length()>=1;)
IO(locale.codecvt.byname_string,locale loc(locale::classic(),new codecvt_byname<T,char,mbstate_t>(string("C")));return use_facet<codecvt<T,char,mbstate_t>>(loc).max_length()>=1;)
#define PUNCT_CASE(flag) \
 IO(locale.moneypunct.flag.decimal_point,struct F:moneypunct<T,flag>{T do_decimal_point() const override{return T('.');}};F f;return f.decimal_point()=='.';) \
 IO(locale.moneypunct.flag.thousands_sep,struct F:moneypunct<T,flag>{T do_thousands_sep() const override{return T(',');}};F f;return f.thousands_sep()==',';)
PUNCT_CASE(true)
PUNCT_CASE(false)
#undef PUNCT_CASE
IO(locale.moneypunct.intl.byname_pointer,locale loc(locale::classic(),new moneypunct_byname<T,true>("C"));return use_facet<moneypunct<T,true>>(loc).frac_digits()==0;)
IO(locale.moneypunct.intl.byname_string,locale loc(locale::classic(),new moneypunct_byname<T,true>(string("C")));return use_facet<moneypunct<T,true>>(loc).frac_digits()==0;)

// Register the same IDs even when the SDK has only a stub syncstream header.
#ifdef IC_SYNCBUF
#define SYNC_IO IO
#else
#define SYNC_IO(id,...) UNSUPPORTED(io.char.id) UNSUPPORTED(io.wchar_t.id)
#endif
SYNC_IO(syncbuf.ctor.default_empty,basic_syncbuf<T> b;return b.get_wrapped()==nullptr;)
SYNC_IO(syncbuf.ctor.wrapped,B sink;basic_syncbuf<T> b(&sink);return b.get_wrapped()==&sink;)
SYNC_IO(syncbuf.ctor.move,B sink;basic_syncbuf<T> a(&sink);basic_syncbuf<T> b(std::move(a));return b.get_wrapped()==&sink;)
SYNC_IO(syncbuf.assign.move,B sink;basic_syncbuf<T> a(&sink),b;b=std::move(a);return b.get_wrapped()==&sink;)
SYNC_IO(syncbuf.swap.member,B sink;basic_syncbuf<T> a(&sink),b;a.swap(b);return b.get_wrapped()==&sink;)
SYNC_IO(syncbuf.swap.free,B sink;basic_syncbuf<T> a(&sink),b;std::swap(a,b);return b.get_wrapped()==&sink;)
SYNC_IO(syncbuf.get_allocator.default_allocator,B sink;basic_syncbuf<T> b(&sink);return b.get_allocator()==allocator<T>{};)
SYNC_IO(syncbuf.emit.contents,B sink;basic_syncbuf<T> b(&sink);b.sputn(abc,3);return b.emit()&&sink.str()==abc;)
SYNC_IO(syncbuf.set_emit_on_sync.enabled,B sink;basic_syncbuf<T> b(&sink);b.set_emit_on_sync(true);b.sputn(abc,3);b.pubsync();return sink.str()==abc;)
SYNC_IO(osyncstream.ctor.streambuf,B sink;basic_osyncstream<T> s(&sink);return s.get_wrapped()==&sink;)
SYNC_IO(osyncstream.ctor.stream,Out out;basic_osyncstream<T> s(out);return s.get_wrapped()==out.rdbuf();)
SYNC_IO(osyncstream.ctor.move,Out out;basic_osyncstream<T> a(out),b(std::move(a));return b.get_wrapped()==out.rdbuf();)
SYNC_IO(osyncstream.assign.move,Out out,other;basic_osyncstream<T> a(out),b(other);b=std::move(a);return b.get_wrapped()==out.rdbuf();)
SYNC_IO(osyncstream.emit.contents,Out out;basic_osyncstream<T> s(out);s<<abc;s.emit();return out.str()==abc;)
SYNC_IO(osyncstream.rdbuf.wrapped,Out out;basic_osyncstream<T> s(out);return s.rdbuf()->get_wrapped()==out.rdbuf();)
SYNC_IO(osyncstream.destructor.flush,Out out;{basic_osyncstream<T> s(out);s<<abc;}return out.str()==abc;)
SYNC_IO(manip.emit_on_flush.enabled,Out out;basic_osyncstream<T> s(out);s<<emit_on_flush<<abc<<flush;return out.str()==abc;)
SYNC_IO(manip.noemit_on_flush.disabled,Out out;basic_osyncstream<T> s(out);s<<noemit_on_flush<<abc<<flush;return out.str().empty();)
SYNC_IO(manip.flush_emit.contents,Out out;basic_osyncstream<T> s(out);s<<abc<<flush_emit;return out.str()==abc;)
#undef SYNC_IO
#ifdef __cpp_lib_format
EXPECT(format.narrow.decimal,format("{}",42)=="42")
EXPECT(format.wide.decimal,format(L"{}",42)==L"42")
EXPECT(format.narrow.locale,format(locale::classic(),"{:L}",42)=="42")
EXPECT(format.wide.locale,format(locale::classic(),L"{:L}",42)==L"42")
EXPECT(format.integer.hex,format("{:#x}",42)=="0x2a")
EXPECT(format.float.precision,format("{:.2f}",4.25)=="4.25")
EXPECT(format.string.align,format("{:>3}","a")=="  a")
EXPECT(format.bool.text,format("{}",true)=="true")
EXPECT(format.char.literal,format("{}",'a')=="a")
EXPECT(format.arguments.reordered,format("{1}{0}",2,4)=="42")
EXPECT(format.braces.escaped,format("{{{}}}",42)=="{42}")
PROBE(format_to.narrow.out,string s;format_to(back_inserter(s),"{}",42);return s=="42";)
PROBE(format_to.wide.out,wstring s;format_to(back_inserter(s),L"{}",42);return s==L"42";)
PROBE(format_to.narrow.locale,string s;format_to(back_inserter(s),locale::classic(),"{}",42);return s=="42";)
PROBE(format_to.wide.locale,wstring s;format_to(back_inserter(s),locale::classic(),L"{}",42);return s==L"42";)
PROBE(format_to_n.narrow.limit,char s[2]{};auto r=format_to_n(s,1,"{}",42);return r.size==2&&r.out==s+1&&s[0]=='4';)
PROBE(format_to_n.wide.limit,wchar_t s[2]{};auto r=format_to_n(s,1,L"{}",42);return r.size==2&&r.out==s+1&&s[0]=='4';)
PROBE(format_to_n.narrow.locale,char s[2]{};auto r=format_to_n(s,1,locale::classic(),"{}",42);return r.size==2&&s[0]=='4';)
PROBE(format_to_n.wide.locale,wchar_t s[2]{};auto r=format_to_n(s,1,locale::classic(),L"{}",42);return r.size==2&&s[0]=='4';)
EXPECT(formatted_size.narrow.count,formatted_size("{}",42)==2)
EXPECT(formatted_size.wide.count,formatted_size(L"{}",42)==2)
EXPECT(formatted_size.narrow.locale,formatted_size(locale::classic(),"{}",42)==2)
EXPECT(formatted_size.wide.locale,formatted_size(locale::classic(),L"{}",42)==2)
PROBE(vformat.narrow.args,int n=42;return vformat("{}",make_format_args(n))=="42";)
PROBE(vformat.wide.args,int n=42;return vformat(L"{}",make_wformat_args(n))==L"42";)
PROBE(vformat.narrow.locale,int n=42;return vformat(locale::classic(),"{}",make_format_args(n))=="42";)
PROBE(vformat.wide.locale,int n=42;return vformat(locale::classic(),L"{}",make_wformat_args(n))==L"42";)
PROBE(vformat.invalid.syntax,try{(void)vformat("{",make_format_args());}catch(const format_error&){return true;}return false;)
PROBE(vformat_to.narrow.out,string s;int n=42;vformat_to(back_inserter(s),"{}",make_format_args(n));return s=="42";)
PROBE(vformat_to.wide.out,wstring s;int n=42;vformat_to(back_inserter(s),L"{}",make_wformat_args(n));return s==L"42";)
PROBE(vformat_to.narrow.locale,string s;int n=42;vformat_to(back_inserter(s),locale::classic(),"{}",make_format_args(n));return s=="42";)
PROBE(vformat_to.wide.locale,wstring s;int n=42;vformat_to(back_inserter(s),locale::classic(),L"{}",make_wformat_args(n));return s==L"42";)
PROBE(format_args.get.valid,int n=42;auto pack=make_format_args(n);format_args args(pack);return bool(args.get(0));)
PROBE(format_args.get.absent,int n=42;auto pack=make_format_args(n);format_args args(pack);return !args.get(1);)
PROBE(format_args.visit.integer,int n=42;auto pack=make_format_args(n);format_args args(pack);return visit_format_arg([](auto v){if constexpr(is_same_v<decltype(v),int>)return v==42;else return false;},args.get(0));)
PROBE(format_parse_context.advance,string_view text="ab";format_parse_context p(text);p.advance_to(p.begin()+1);return *p.begin()=='b'&&p.end()-p.begin()==1;)
PROBE(format_parse_context.next_arg_id,format_parse_context p("",2);return p.next_arg_id()==0&&p.next_arg_id()==1;)
PROBE(format_parse_context.check_arg_id,format_parse_context p("",2);p.check_arg_id(1);try{(void)p.next_arg_id();}catch(const format_error&){return true;}return false;)
#else
UNSUPPORTED(io.format)
#endif
#if __has_include(<strstream>)
PROBE(strstreambuf.buffer.read,char data[]="abc";strstreambuf b(data,3);return b.sgetc()=='a';)
PROBE(strstreambuf.buffer.const_read,const char data[]="abc";strstreambuf b(data,3);return b.sgetc()=='a';)
PROBE(strstreambuf.pcount.write,strstreambuf b;b.sputn("abc",3);return b.pcount()==3;)
PROBE(strstreambuf.freeze.dynamic,strstreambuf b;b.sputn("abc",3);auto p=b.str();b.freeze(false);return p&&string(p,3)=="abc";)
PROBE(istrstream.read.contents,istrstream s("abc");string out;s>>out;return out=="abc";)
PROBE(istrstream.read.count,istrstream s("abc",2);string out;s>>out;return out=="ab";)
PROBE(istrstream.rdbuf.first,istrstream s("abc");return s.rdbuf()->sgetc()=='a';)
PROBE(istrstream.str.input,istrstream s("abc");return string(s.str(),3)=="abc";)
PROBE(ostrstream.write.contents,char data[8]{};ostrstream s(data,8);s<<"abc"<<ends;return string(data)=="abc";)
PROBE(ostrstream.pcount.length,ostrstream s;s<<"abc";return s.pcount()==3;)
PROBE(ostrstream.str.dynamic,ostrstream s;s<<"abc";auto p=s.str();s.freeze(false);return p&&string(p,3)=="abc";)
PROBE(ostrstream.rdbuf.output,ostrstream s;s.rdbuf()->sputc('a');return s.pcount()==1;)
PROBE(strstream.write.contents,char data[8]{};strstream s(data,8);s<<"abc"<<ends;return string(data)=="abc";)
PROBE(strstream.pcount.length,strstream s;s<<"abc";return s.pcount()==3;)
PROBE(strstream.str.dynamic,strstream s;s<<"abc";auto p=s.str();s.freeze(false);return p&&string(p,3)=="abc";)
PROBE(strstream.rdbuf.output,strstream s;s.rdbuf()->sputc('a');return s.pcount()==1;)
#else
UNSUPPORTED(io.strstream)
#endif
#if __has_include(<codecvt>)
PROBE(codecvt_utf8.in.ascii,codecvt_utf8<wchar_t> cv;mbstate_t st{};char src[]="abc";const char* next{};wchar_t out[4]{},*end{};return cv.in(st,src,src+3,next,out,out+3,end)==codecvt_base::ok&&wstring(out)==L"abc";)
PROBE(codecvt_utf8.out.non_ascii,codecvt_utf8<wchar_t> cv;mbstate_t st{};wchar_t src[]=L"あ";const wchar_t* next{};char out[4]{},*end{};return cv.out(st,src,src+1,next,out,out+3,end)==codecvt_base::ok&&string(out)=="あ";)
PROBE(codecvt_utf16.out.ascii,codecvt_utf16<wchar_t> cv;mbstate_t st{};wchar_t src[]=L"a";const wchar_t* next{};char out[3]{},*end{};return cv.out(st,src,src+1,next,out,out+2,end)==codecvt_base::ok&&out[0]==0&&out[1]=='a';)
PROBE(codecvt_utf8_utf16.in.non_ascii,codecvt_utf8_utf16<char16_t> cv;mbstate_t st{};char src[]="あ";const char* next{};char16_t out[3]{},*end{};return cv.in(st,src,src+3,next,out,out+2,end)==codecvt_base::ok&&u16string(out)==u"あ";)
PROBE(wstring_convert.from_bytes.utf8,wstring_convert<codecvt_utf8<wchar_t>> cv;return cv.from_bytes("あ")==L"あ";)
PROBE(wstring_convert.to_bytes.utf8,wstring_convert<codecvt_utf8<wchar_t>> cv;return cv.to_bytes(L"あ")=="あ";)
PROBE(wstring_convert.converted.count,wstring_convert<codecvt_utf8<wchar_t>> cv;cv.from_bytes("abc");return cv.converted()==3;)
PROBE(wstring_convert.from_bytes.single,wstring_convert<codecvt_utf8<wchar_t>> cv;return cv.from_bytes('a')==L"a";)
PROBE(wstring_convert.from_bytes.string,wstring_convert<codecvt_utf8<wchar_t>> cv;return cv.from_bytes(string("あ"))==L"あ";)
PROBE(wstring_convert.from_bytes.range,wstring_convert<codecvt_utf8<wchar_t>> cv;string x("abc");return cv.from_bytes(x.data(),x.data()+2)==L"ab";)
PROBE(wstring_convert.to_bytes.single,wstring_convert<codecvt_utf8<wchar_t>> cv;return cv.to_bytes(L'a')=="a";)
PROBE(wstring_convert.to_bytes.string,wstring_convert<codecvt_utf8<wchar_t>> cv;return cv.to_bytes(wstring(L"あ"))=="あ";)
PROBE(wstring_convert.to_bytes.range,wstring_convert<codecvt_utf8<wchar_t>> cv;wstring x(L"abc");return cv.to_bytes(x.data(),x.data()+2)=="ab";)
PROBE(wstring_convert.from_bytes.invalid,wstring_convert<codecvt_utf8<wchar_t>> cv;try{(void)cv.from_bytes(char(0xff));}catch(const range_error&){return true;}return false;)
PROBE(wstring_convert.from_bytes.recover,wstring_convert<codecvt_utf8<wchar_t>> cv("err",L"err");return cv.from_bytes(char(0xff))==L"err";)
PROBE(wstring_convert.state.initial,wstring_convert<codecvt_utf8<wchar_t>> cv(new codecvt_utf8<wchar_t>,mbstate_t{});auto st=cv.state();return mbsinit(&st)!=0;)
PROBE(wbuffer_convert.state.initial,stringbuf b;wbuffer_convert<codecvt_utf8<wchar_t>> cv(&b);auto st=cv.state();return mbsinit(&st)!=0;)
PROBE(wbuffer_convert.rdbuf.underlying,stringbuf b;wbuffer_convert<codecvt_utf8<wchar_t>> cv(&b);return cv.rdbuf()==&b;)
PROBE(wbuffer_convert.rdbuf.replace,stringbuf a,b;wbuffer_convert<codecvt_utf8<wchar_t>> cv(&a);return cv.rdbuf(&b)==&a;)
#else
UNSUPPORTED(io.codecvt)
#endif
#undef IO
#undef STREAM_PROBE
