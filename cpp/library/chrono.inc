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
#define CLOCK_MATRIX(clocktype) \
  DATE_EXPECT(clocktype.trait,is_clock_v<clocktype>) \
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
