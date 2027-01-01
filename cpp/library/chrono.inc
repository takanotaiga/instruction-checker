// Use local using-directives so clock and calendar names are unambiguous.
#define DATE_CHECK(id, ...) PROBE(chrono.id, using namespace std::chrono; __VA_ARGS__)
#define DATE_EXPECT(id, ...) DATE_CHECK(id, return (__VA_ARGS__);)
#define DURATION_CASE(unit, op, ...) DATE_CHECK(duration.unit.op, unit t{7}; __VA_ARGS__)
#define DURATION_MATRIX(unit) \
  DURATION_CASE(unit,count,return t.count()==7;) \
  DURATION_CASE(unit,plus,return +t==unit{7};) \
  DURATION_CASE(unit,negate,return -t==unit{-7};) \
  DURATION_CASE(unit,increment_prefix,return ++t==unit{8};) \
  DURATION_CASE(unit,increment_postfix,return t++==unit{7}&&t.count()==8;) \
  DURATION_CASE(unit,decrement_prefix,return --t==unit{6};) \
  DURATION_CASE(unit,decrement_postfix,return t--==unit{7}&&t.count()==6;) \
  DURATION_CASE(unit,add_assign,t+=unit{3};return t.count()==10;) \
  DURATION_CASE(unit,subtract_assign,t-=unit{3};return t.count()==4;) \
  DURATION_CASE(unit,multiply_assign,t*=3;return t.count()==21;) \
  DURATION_CASE(unit,divide_assign,t/=3;return t.count()==2;) \
  DURATION_CASE(unit,remainder_assign,t%=3;return t.count()==1;) \
  DURATION_CASE(unit,remainder_duration_assign,t%=unit{3};return t.count()==1;) \
  DURATION_CASE(unit,add,return (t+unit{2}).count()==9;) \
  DURATION_CASE(unit,subtract,return (t-unit{2}).count()==5;) \
  DURATION_CASE(unit,multiply,return (t*2).count()==14;) \
  DURATION_CASE(unit,multiply_left,return (2*t).count()==14;) \
  DURATION_CASE(unit,divide,return (t/2).count()==3;) \
  DURATION_CASE(unit,divide_duration,return t/unit{2}==3;) \
  DURATION_CASE(unit,remainder,return (t%2).count()==1;) \
  DURATION_CASE(unit,remainder_duration,return (t%unit{2}).count()==1;) \
  DURATION_CASE(unit,equal,return t==unit{7};) \
  DURATION_CASE(unit,compare,return (t<=>unit{8})<0;) \
  DATE_EXPECT(duration.unit.zero,unit::zero().count()==0) \
  DATE_EXPECT(duration.unit.min,unit::min().count()==numeric_limits<unit::rep>::lowest()) \
  DATE_EXPECT(duration.unit.max,unit::max().count()==numeric_limits<unit::rep>::max())
DURATION_MATRIX(nanoseconds)
DURATION_MATRIX(microseconds)
DURATION_MATRIX(milliseconds)
DURATION_MATRIX(seconds)
DURATION_MATRIX(minutes)
DURATION_MATRIX(hours)
DURATION_MATRIX(days)
DURATION_MATRIX(weeks)
DURATION_MATRIX(months)
DURATION_MATRIX(years)
#undef DURATION_MATRIX
#undef DURATION_CASE
DATE_EXPECT(duration.cast.negative,duration_cast<seconds>(-1999ms)==-1s)
DATE_EXPECT(duration.cast.fraction,duration_cast<duration<double>>(1250ms).count()==1.25)
DATE_EXPECT(duration.cast.weeks,duration_cast<days>(weeks{2}).count()==14)
DATE_EXPECT(duration.cast.years,duration_cast<months>(years{1}).count()==12)
DATE_EXPECT(duration.floor.negative,chrono::floor<seconds>(-1200ms)==-2s)
DATE_EXPECT(duration.ceil.negative,chrono::ceil<seconds>(-1200ms)==-1s)
DATE_EXPECT(duration.round.half_even,chrono::round<seconds>(2500ms)==2s)
DATE_EXPECT(duration.round.half_odd,chrono::round<seconds>(3500ms)==4s)
DATE_EXPECT(duration.abs.negative,chrono::abs(-7ms)==7ms)
DATE_EXPECT(duration_values.zero,duration_values<int>::zero()==0)
DATE_EXPECT(duration_values.min,duration_values<int>::min()==numeric_limits<int>::lowest())
DATE_EXPECT(duration_values.max,duration_values<int>::max()==numeric_limits<int>::max())
DATE_EXPECT(literals.hours,2h==120min)
DATE_EXPECT(literals.minutes,2min==120s)
DATE_EXPECT(literals.seconds,2s==2000ms)
DATE_EXPECT(literals.milliseconds,2ms==2000us)
DATE_EXPECT(literals.microseconds,2us==2000ns)
DATE_EXPECT(literals.nanoseconds,2ns==nanoseconds{2})
DATE_EXPECT(literals.hours_fraction,1.5h==90min)
DATE_EXPECT(literals.minutes_fraction,1.5min==90s)
DATE_EXPECT(literals.seconds_fraction,1.5s==1500ms)
DATE_EXPECT(literals.milliseconds_fraction,1.5ms==1500us)
DATE_EXPECT(literals.microseconds_fraction,1.5us==1500ns)
DATE_EXPECT(literals.nanoseconds_fraction,1.5ns+0.5ns==2ns)
DATE_EXPECT(literals.day,2d==day{2})
DATE_EXPECT(literals.year,2024y==year{2024})

#define TIME_CASE(clocktype,op,...) DATE_CHECK(time_point.clocktype.op,using TP=time_point<clocktype,seconds>;TP t{7s}; __VA_ARGS__)
// Older Apple libc++ has calendar support but no is_clock trait.
#if !defined(_LIBCPP_VERSION) || __has_include(<__chrono/is_clock.h>)
#define CLOCK_TRAIT(clocktype) DATE_EXPECT(clocktype.trait,is_clock_v<clocktype>)
#else
#define CLOCK_TRAIT(clocktype) UNSUPPORTED(chrono.clocktype.trait)
#endif
#define CLOCK_MATRIX(clocktype) \
  CLOCK_TRAIT(clocktype) \
  DATE_CHECK(clocktype.now,auto t=clocktype::now();return t>=clocktype::time_point::min() && t<=clocktype::time_point::max();) \
  TIME_CASE(clocktype,time_since_epoch,return t.time_since_epoch()==7s;) \
  TIME_CASE(clocktype,increment_prefix,return (++t).time_since_epoch()==8s;) \
  TIME_CASE(clocktype,increment_postfix,return t++.time_since_epoch()==7s&&t.time_since_epoch()==8s;) \
  TIME_CASE(clocktype,decrement_prefix,return (--t).time_since_epoch()==6s;) \
  TIME_CASE(clocktype,decrement_postfix,return t--.time_since_epoch()==7s&&t.time_since_epoch()==6s;) \
  TIME_CASE(clocktype,add_assign,t+=2s;return t==TP{9s};) \
  TIME_CASE(clocktype,subtract_assign,t-=2s;return t==TP{5s};) \
  TIME_CASE(clocktype,add,return t+2s==TP{9s};) \
  TIME_CASE(clocktype,add_left,return 2s+t==TP{9s};) \
  TIME_CASE(clocktype,subtract,return t-2s==TP{5s};) \
  TIME_CASE(clocktype,subtract_point,return t-TP{2s}==5s;) \
  TIME_CASE(clocktype,compare,return (t<=>TP{8s})<0;) \
  TIME_CASE(clocktype,equal,return t==TP{7s};) \
  TIME_CASE(clocktype,cast,return time_point_cast<milliseconds>(t).time_since_epoch()==7000ms;) \
  TIME_CASE(clocktype,round,return chrono::round<seconds>(t+500ms)==TP{8s};) \
  TIME_CASE(clocktype,floor,return chrono::floor<seconds>(t+1ms)==t;) \
  TIME_CASE(clocktype,ceil,return chrono::ceil<seconds>(t+1ms)==TP{8s};) \
  DATE_EXPECT(time_point.clocktype.min,(time_point<clocktype,seconds>::min().time_since_epoch()==seconds::min())) \
  DATE_EXPECT(time_point.clocktype.max,(time_point<clocktype,seconds>::max().time_since_epoch()==seconds::max()))
CLOCK_MATRIX(system_clock)
CLOCK_MATRIX(steady_clock)
CLOCK_MATRIX(high_resolution_clock)
CLOCK_MATRIX(file_clock)
#undef CLOCK_MATRIX
#undef CLOCK_TRAIT
#undef TIME_CASE
DATE_EXPECT(system_clock.from_time_t,system_clock::from_time_t(0)==system_clock::time_point{})
DATE_EXPECT(system_clock.to_time_t,system_clock::to_time_t(sys_seconds{42s})==42)
DATE_EXPECT(steady_clock.monotonic,steady_clock::is_steady)
DATE_EXPECT(file_clock.to_sys,file_clock::to_sys(file_clock::from_sys(sys_seconds{3s}))==sys_seconds{3s})
DATE_EXPECT(file_clock.from_sys,file_clock::from_sys(file_clock::to_sys(file_time<seconds>{2s}))==file_time<seconds>{2s})

#define CALENDAR_ARITHMETIC(type,unit) \
  DATE_CHECK(type.pre_increment,type t{2};return ++t==type{3};) \
  DATE_CHECK(type.post_increment,type t{2};return t++==type{2}&&t==type{3};) \
  DATE_CHECK(type.pre_decrement,type t{2};return --t==type{1};) \
  DATE_CHECK(type.post_decrement,type t{2};return t--==type{2}&&t==type{1};) \
  DATE_CHECK(type.add_assign,type t{2};t+=unit{2};return t==type{4};) \
  DATE_CHECK(type.subtract_assign,type t{2};t-=unit{1};return t==type{1};) \
  DATE_EXPECT(type.add,type{2}+unit{2}==type{4}) \
  DATE_EXPECT(type.add_left,unit{2}+type{2}==type{4}) \
  DATE_EXPECT(type.subtract,type{2}-unit{1}==type{1}) \
  DATE_EXPECT(type.difference,type{3}-type{1}==unit{2}) \
  DATE_EXPECT(type.valid,type{2}.ok()) \
  DATE_EXPECT(type.equal,type{2}==type{2})
CALENDAR_ARITHMETIC(day,days)
CALENDAR_ARITHMETIC(month,months)
CALENDAR_ARITHMETIC(year,years)
CALENDAR_ARITHMETIC(weekday,days)
#undef CALENDAR_ARITHMETIC
DATE_EXPECT(day.invalid,!day{0}.ok())
DATE_EXPECT(day.convert,unsigned(day{31})==31)
DATE_EXPECT(day.compare,(day{1}<=>day{2})<0)
DATE_EXPECT(month.invalid,!month{13}.ok())
DATE_EXPECT(month.convert,unsigned(September)==9)
DATE_EXPECT(month.compare,(January<=>December)<0)
DATE_EXPECT(month.wrap,December+months{1}==January)
DATE_EXPECT(year.invalid,!year{-32768}.ok())
DATE_EXPECT(year.convert,int(2024y)==2024)
DATE_EXPECT(year.compare,(2023y<=>2024y)<0)
DATE_EXPECT(year.positive,+2024y==year{2024})
DATE_EXPECT(year.negate,-2024y==year{-2024})
DATE_EXPECT(year.min,int(year::min())==-32767)
DATE_EXPECT(year.max,int(year::max())==32767)
DATE_EXPECT(year.leap_century,(2000y).is_leap())
DATE_EXPECT(year.nonleap_century,!(1900y).is_leap())
DATE_EXPECT(weekday.invalid,!weekday{8}.ok())
DATE_EXPECT(weekday.c_encoding,Sunday.c_encoding()==0)
DATE_EXPECT(weekday.iso_encoding,Sunday.iso_encoding()==7)
DATE_EXPECT(weekday.from_sys_days,weekday{sys_days{}}==Thursday)
DATE_EXPECT(weekday.from_local_days,weekday{local_days{}}==Thursday)
DATE_EXPECT(weekday.wrap,Saturday+days{1}==Sunday)
DATE_EXPECT(weekday_indexed.weekday,Wednesday[3].weekday()==Wednesday)
DATE_EXPECT(weekday_indexed.index,Wednesday[3].index()==3)
DATE_EXPECT(weekday_indexed.valid,Wednesday[3].ok())
DATE_EXPECT(weekday_indexed.invalid,!Wednesday[0].ok())
DATE_EXPECT(weekday_indexed.equal,Wednesday[3]==weekday_indexed{Wednesday,3})
DATE_EXPECT(weekday_last.weekday,Thursday[last].weekday()==Thursday)
DATE_EXPECT(weekday_last.valid,Thursday[last].ok())
DATE_EXPECT(weekday_last.equal,Thursday[last]==weekday_last{Thursday})
DATE_EXPECT(month_day.month,(February/29).month()==February)
DATE_EXPECT(month_day.day,(February/29).day()==29d)
DATE_EXPECT(month_day.valid,(February/29).ok())
DATE_EXPECT(month_day.invalid,!(February/30).ok())
DATE_EXPECT(month_day.compare,((February/28)<=>(February/29))<0)
DATE_EXPECT(month_day.reverse,29d/February==February/29)
DATE_EXPECT(month_day.integer_month,2/29d==February/29)
DATE_EXPECT(month_day.reverse_integer,29d/2==February/29)
DATE_EXPECT(month_day_last.month,(February/last).month()==February)
DATE_EXPECT(month_day_last.valid,(February/last).ok())
DATE_EXPECT(month_day_last.reverse,last/February==February/last)
DATE_EXPECT(month_day_last.integer_month,2/last==February/last)
DATE_EXPECT(month_day_last.reverse_integer,last/2==February/last)
DATE_EXPECT(month_day_last.compare,((January/last)<=>(February/last))<0)
DATE_EXPECT(month_weekday.month,(February/Friday[1]).month()==February)
DATE_EXPECT(month_weekday.weekday_indexed,(February/Friday[1]).weekday_indexed()==Friday[1])
DATE_EXPECT(month_weekday.valid,(February/Friday[1]).ok())
DATE_EXPECT(month_weekday.reverse,Friday[1]/February==February/Friday[1])
DATE_EXPECT(month_weekday.integer_month,2/Friday[1]==February/Friday[1])
DATE_EXPECT(month_weekday.reverse_integer,Friday[1]/2==February/Friday[1])
DATE_EXPECT(month_weekday_last.month,(February/Friday[last]).month()==February)
DATE_EXPECT(month_weekday_last.weekday_last,(February/Friday[last]).weekday_last()==Friday[last])
DATE_EXPECT(month_weekday_last.valid,(February/Friday[last]).ok())
DATE_EXPECT(month_weekday_last.reverse,Friday[last]/February==February/Friday[last])
DATE_EXPECT(month_weekday_last.integer_month,2/Friday[last]==February/Friday[last])
DATE_EXPECT(month_weekday_last.reverse_integer,Friday[last]/2==February/Friday[last])

#define CALENDAR_COMPOSITE(type, suffix) \
  DATE_EXPECT(type.year,(2024y/February suffix).year()==2024y) \
  DATE_EXPECT(type.month,(2024y/February suffix).month()==February) \
  DATE_EXPECT(type.valid,(2024y/February suffix).ok()) \
  DATE_EXPECT(type.add_months,(2024y/December suffix)+months{1}==(2025y/January suffix)) \
  DATE_EXPECT(type.add_months_left,months{1}+(2024y/December suffix)==(2025y/January suffix)) \
  DATE_EXPECT(type.subtract_months,(2025y/January suffix)-months{1}==(2024y/December suffix)) \
  DATE_EXPECT(type.add_years,(2024y/January suffix)+years{1}==(2025y/January suffix)) \
  DATE_EXPECT(type.add_years_left,years{1}+(2024y/January suffix)==(2025y/January suffix)) \
  DATE_EXPECT(type.subtract_years,(2025y/January suffix)-years{1}==(2024y/January suffix)) \
  DATE_CHECK(type.add_months_assign,auto t=2024y/December suffix;t+=months{1};return t==(2025y/January suffix);) \
  DATE_CHECK(type.subtract_months_assign,auto t=2025y/January suffix;t-=months{1};return t==(2024y/December suffix);) \
  DATE_CHECK(type.add_years_assign,auto t=2024y/January suffix;t+=years{1};return t==(2025y/January suffix);) \
  DATE_CHECK(type.subtract_years_assign,auto t=2025y/January suffix;t-=years{1};return t==(2024y/January suffix);)
CALENDAR_COMPOSITE(year_month,)
CALENDAR_COMPOSITE(year_month_day,/15)
CALENDAR_COMPOSITE(year_month_day_last,/last)
CALENDAR_COMPOSITE(year_month_weekday,/Friday[2])
CALENDAR_COMPOSITE(year_month_weekday_last,/Friday[last])
#undef CALENDAR_COMPOSITE
DATE_EXPECT(year_month.integer_month,2024y/3==2024y/March)
DATE_EXPECT(year_month.difference,(2025y/January)-(2024y/November)==months{2})
DATE_EXPECT(year_month.compare,((2024y/January)<=>(2024y/February))<0)
DATE_EXPECT(year_month_day.nonleap,!(2023y/February/29).ok())
DATE_EXPECT(year_month_day.day,(2024y/February/29).day()==29d)
DATE_EXPECT(year_month_day.compose,2024y/(February/29)==2024y/February/29)
DATE_EXPECT(year_month_day.reverse,(February/29)/2024y==2024y/February/29)
DATE_EXPECT(year_month_day.reverse_integer,(February/29)/2024==2024y/February/29)
DATE_EXPECT(year_month_day.compare,((2024y/January/2)<=>(2024y/January/3))<0)
DATE_EXPECT(year_month_day.from_sys,year_month_day{sys_days{}}==1970y/January/1)
DATE_EXPECT(year_month_day.from_local,year_month_day{local_days{}}==1970y/January/1)
DATE_EXPECT(year_month_day.to_sys,sys_days{1970y/January/2}.time_since_epoch()==days{1})
DATE_EXPECT(year_month_day.to_local,local_days{1970y/January/2}.time_since_epoch()==days{1})
DATE_EXPECT(year_month_day.from_last,year_month_day{2024y/February/last}==2024y/February/29)
DATE_EXPECT(year_month_day_last.day,(2024y/February/last).day()==29d)
DATE_EXPECT(year_month_day_last.month_day_last,(2024y/February/last).month_day_last()==February/last)
DATE_EXPECT(year_month_day_last.compose,2024y/(February/last)==2024y/February/last)
DATE_EXPECT(year_month_day_last.reverse,(February/last)/2024y==2024y/February/last)
DATE_EXPECT(year_month_day_last.reverse_integer,(February/last)/2024==2024y/February/last)
DATE_EXPECT(year_month_day_last.compare,((2024y/January/last)<=>(2024y/February/last))<0)
DATE_EXPECT(year_month_day_last.to_sys,sys_days{1970y/January/last}==sys_days{days{30}})
DATE_EXPECT(year_month_day_last.to_local,local_days{1970y/January/last}==local_days{days{30}})
DATE_EXPECT(year_month_weekday.weekday,(2024y/January/Friday[1]).weekday()==Friday)
DATE_EXPECT(year_month_weekday.index,(2024y/January/Friday[1]).index()==1)
DATE_EXPECT(year_month_weekday.weekday_indexed,(2024y/January/Friday[1]).weekday_indexed()==Friday[1])
DATE_EXPECT(year_month_weekday.compose,2024y/(January/Friday[1])==2024y/January/Friday[1])
DATE_EXPECT(year_month_weekday.reverse,(January/Friday[1])/2024y==2024y/January/Friday[1])
DATE_EXPECT(year_month_weekday.reverse_integer,(January/Friday[1])/2024==2024y/January/Friday[1])
DATE_EXPECT(year_month_weekday.from_sys,year_month_weekday{sys_days{}}==1970y/January/Thursday[1])
DATE_EXPECT(year_month_weekday.from_local,year_month_weekday{local_days{}}==1970y/January/Thursday[1])
DATE_EXPECT(year_month_weekday.to_sys,sys_days{1970y/January/Thursday[1]}==sys_days{})
DATE_EXPECT(year_month_weekday.to_local,local_days{1970y/January/Thursday[1]}==local_days{})
DATE_EXPECT(year_month_weekday_last.weekday,(2024y/January/Friday[last]).weekday()==Friday)
DATE_EXPECT(year_month_weekday_last.weekday_last,(2024y/January/Friday[last]).weekday_last()==Friday[last])
DATE_EXPECT(year_month_weekday_last.compose,2024y/(January/Friday[last])==2024y/January/Friday[last])
DATE_EXPECT(year_month_weekday_last.reverse,(January/Friday[last])/2024y==2024y/January/Friday[last])
DATE_EXPECT(year_month_weekday_last.reverse_integer,(January/Friday[last])/2024==2024y/January/Friday[last])
DATE_EXPECT(year_month_weekday_last.to_sys,sys_days{1970y/January/Thursday[last]}==sys_days{days{28}})
DATE_EXPECT(year_month_weekday_last.to_local,local_days{1970y/January/Thursday[last]}==local_days{days{28}})

DATE_EXPECT(hh_mm_ss.negative,hh_mm_ss{-1s}.is_negative())
DATE_EXPECT(hh_mm_ss.hours,hh_mm_ss{26h+42min}.hours()==26h)
DATE_EXPECT(hh_mm_ss.minutes,hh_mm_ss{26h+42min}.minutes()==42min)
DATE_EXPECT(hh_mm_ss.seconds,hh_mm_ss{26h+42min+8s}.seconds()==8s)
DATE_EXPECT(hh_mm_ss.subseconds,hh_mm_ss{1s+23ms}.subseconds()==23ms)
DATE_EXPECT(hh_mm_ss.to_duration,hh_mm_ss{-147ms}.to_duration()==-147ms)
DATE_EXPECT(hh_mm_ss.convert,static_cast<milliseconds>(hh_mm_ss{42ms})==42ms)
DATE_EXPECT(is_am.midnight,is_am(0h))
DATE_EXPECT(is_pm.noon,is_pm(12h))
DATE_EXPECT(make12.midnight,make12(0h)==12h)
DATE_EXPECT(make24.midnight,make24(12h,false)==0h)
DATE_EXPECT(make24.evening,make24(6h,true)==18h)

#if defined(__cpp_lib_format)
#define CHRONO_TEXT(label, value) \
  DATE_CHECK(label.stream,ostringstream s;s<<(value);return !s.str().empty();) \
  DATE_CHECK(label.format,auto t=(value);ostringstream s;s<<t;return format("{}",t)==s.str();)
#else
#define CHRONO_TEXT(label,value) UNSUPPORTED(chrono.label.stream) UNSUPPORTED(chrono.label.format)
#endif
CHRONO_TEXT(duration,42ms)
CHRONO_TEXT(sys_time,sys_seconds{1s})
CHRONO_TEXT(local_time,local_seconds{1s})
CHRONO_TEXT(day,12d)
CHRONO_TEXT(month,May)
CHRONO_TEXT(year,2024y)
CHRONO_TEXT(weekday,Tuesday)
CHRONO_TEXT(weekday_indexed,Tuesday[1])
CHRONO_TEXT(weekday_last,Tuesday[last])
CHRONO_TEXT(month_day,May/12)
CHRONO_TEXT(month_day_last,May/last)
CHRONO_TEXT(month_weekday,May/Tuesday[1])
#if defined(_LIBCPP_VERSION) && defined(__cpp_lib_format)
DATE_CHECK(month_weekday_last.stream,ostringstream s;s<<(May/Tuesday[last]);return !s.str().empty();)
// libc++ cannot instantiate this formatter on Apple clang 21.
UNSUPPORTED(chrono.month_weekday_last.format)
#else
CHRONO_TEXT(month_weekday_last,May/Tuesday[last])
#endif
CHRONO_TEXT(year_month,2024y/May)
CHRONO_TEXT(year_month_day,2024y/May/12)
CHRONO_TEXT(year_month_day_last,2024y/May/last)
CHRONO_TEXT(year_month_weekday,2024y/May/Tuesday[1])
CHRONO_TEXT(year_month_weekday_last,2024y/May/Tuesday[last])
CHRONO_TEXT(hh_mm_ss,hh_mm_ss{1h+42min+3s})
#undef CHRONO_TEXT

// libstdc++ 13 ships the timezone APIs before advertising complete parsing.
#if __cpp_lib_chrono >= 201907L || (defined(_GLIBCXX_RELEASE) && _GLIBCXX_RELEASE >= 13 && _GLIBCXX_USE_CXX11_ABI)
#define TZ_CHECK DATE_CHECK
#else
#define TZ_CHECK(id,...) UNSUPPORTED(chrono.id)
#endif
TZ_CHECK(utc_clock.now,return utc_clock::now().time_since_epoch()>0s;)
TZ_CHECK(utc_clock.from_sys,return utc_clock::from_sys(sys_seconds{})==utc_seconds{};)
TZ_CHECK(utc_clock.to_sys,return utc_clock::to_sys(utc_seconds{})==sys_seconds{};)
TZ_CHECK(tai_clock.now,return tai_clock::now().time_since_epoch()>0s;)
TZ_CHECK(tai_clock.to_utc,return tai_clock::to_utc(tai_seconds{378691210s})==utc_seconds{};)
TZ_CHECK(tai_clock.from_utc,return tai_clock::from_utc(utc_seconds{})==tai_seconds{378691210s};)
TZ_CHECK(gps_clock.now,return gps_clock::now().time_since_epoch()>0s;)
TZ_CHECK(gps_clock.to_utc,return gps_clock::to_utc(gps_seconds{})==utc_seconds{315964809s};)
TZ_CHECK(gps_clock.from_utc,return gps_clock::from_utc(utc_seconds{315964809s})==gps_seconds{};)
TZ_CHECK(clock_cast.utc,return clock_cast<utc_clock>(sys_seconds{})==utc_seconds{};)
TZ_CHECK(clock_time_conversion.utc,return clock_time_conversion<utc_clock,system_clock>{}(sys_seconds{})==utc_seconds{};)
TZ_CHECK(get_tzdb.version,return !get_tzdb().version.empty();)
TZ_CHECK(get_tzdb_list.front,return &get_tzdb_list().front()==&get_tzdb();)
TZ_CHECK(tzdb_list.begin,auto& db=get_tzdb_list();return db.begin()!=db.end();)
TZ_CHECK(tzdb_list.cbegin,auto& db=get_tzdb_list();return db.cbegin()!=db.cend();)
TZ_CHECK(reload_tzdb.version,return !reload_tzdb().version.empty();)
TZ_CHECK(remote_version.nonempty,return !remote_version().empty();)
TZ_CHECK(tzdb.locate_zone,return get_tzdb().locate_zone("UTC")!=nullptr;)
TZ_CHECK(tzdb.current_zone,return get_tzdb().current_zone()!=nullptr;)
TZ_CHECK(locate_zone.utc,return locate_zone("UTC")!=nullptr;)
TZ_CHECK(current_zone.valid,return current_zone()!=nullptr;)
TZ_CHECK(time_zone.name,return !locate_zone("UTC")->name().empty();)
TZ_CHECK(time_zone.equal,return *locate_zone("UTC")==*locate_zone("UTC");)
TZ_CHECK(time_zone.compare,return (*locate_zone("UTC")<=>*locate_zone("UTC"))==0;)
TZ_CHECK(time_zone.get_info_sys,return locate_zone("UTC")->get_info(sys_seconds{}).offset==0s;)
TZ_CHECK(time_zone.get_info_local,return locate_zone("UTC")->get_info(local_seconds{}).result==local_info::unique;)
TZ_CHECK(time_zone.to_local,return locate_zone("UTC")->to_local(sys_seconds{7s})==local_seconds{7s};)
TZ_CHECK(time_zone.to_sys,return locate_zone("UTC")->to_sys(local_seconds{7s})==sys_seconds{7s};)
TZ_CHECK(time_zone.choose,return locate_zone("UTC")->to_sys(local_seconds{7s},choose::latest)==sys_seconds{7s};)
TZ_CHECK(time_zone_link.name,auto& l=get_tzdb().links;return !l.empty()&&!l.front().name().empty();)
TZ_CHECK(time_zone_link.target,auto& l=get_tzdb().links;return !l.empty()&&!l.front().target().empty();)
TZ_CHECK(zoned_traits.default_zone,return zoned_traits<const time_zone*>::default_zone()==locate_zone("UTC");)
TZ_CHECK(zoned_traits.locate_zone,return zoned_traits<const time_zone*>::locate_zone("UTC")==locate_zone("UTC");)
TZ_CHECK(zoned_time.get_time_zone,return zoned_seconds{}.get_time_zone()==locate_zone("UTC");)
TZ_CHECK(zoned_time.get_sys_time,return zoned_seconds{"UTC",local_seconds{3s}}.get_sys_time()==sys_seconds{3s};)
TZ_CHECK(zoned_time.get_local_time,return zoned_seconds{"UTC",sys_seconds{3s}}.get_local_time()==local_seconds{3s};)
TZ_CHECK(zoned_time.get_info,return zoned_seconds{"UTC",sys_seconds{3s}}.get_info().offset==0s;)
TZ_CHECK(zoned_time.assign_sys,zoned_seconds t{};t=sys_seconds{2s};return t.get_sys_time()==sys_seconds{2s};)
TZ_CHECK(zoned_time.assign_local,zoned_seconds t{};t=local_seconds{2s};return t.get_local_time()==local_seconds{2s};)
TZ_CHECK(zoned_time.convert_sys,return static_cast<sys_seconds>(zoned_seconds{})==sys_seconds{};)
TZ_CHECK(zoned_time.convert_local,return static_cast<local_seconds>(zoned_seconds{})==local_seconds{};)
TZ_CHECK(zoned_time.equal,return zoned_seconds{}==zoned_seconds{"UTC",sys_seconds{}};)
TZ_CHECK(get_leap_second_info.epoch,return !get_leap_second_info(utc_seconds{}).is_leap_second;)
TZ_CHECK(leap_second.date,auto& l=get_tzdb().leap_seconds;return !l.empty()&&l.front().date()>sys_seconds{};)
TZ_CHECK(leap_second.value,auto& l=get_tzdb().leap_seconds;return !l.empty()&&l.front().value()==1s;)
#undef TZ_CHECK
#if __cpp_lib_chrono >= 201907L || (defined(_GLIBCXX_RELEASE) && _GLIBCXX_RELEASE >= 14)
#define PARSE_CHECK DATE_CHECK
#else
#define PARSE_CHECK(id,...) UNSUPPORTED(chrono.id)
#endif
PARSE_CHECK(parse.date,istringstream s("2024-02-29");year_month_day t{};s>>parse("%F",t);return !s.fail()&&t==2024y/February/29;)
PARSE_CHECK(parse.invalid,istringstream s("2023-02-29");year_month_day t{};s>>parse("%F",t);return s.fail();)
PARSE_CHECK(from_stream.date,istringstream s("2024-02-29");year_month_day t{};from_stream(s,"%F",t);return !s.fail()&&t==2024y/February/29;)
PARSE_CHECK(from_stream.duration,istringstream s("01:02:03");seconds t{};from_stream(s,"%T",t);return !s.fail()&&t==1h+2min+3s;)
#undef PARSE_CHECK
#undef DATE_CHECK
#undef DATE_EXPECT
