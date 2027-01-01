// Test the declarations selected by the same compiler and SDK as the suite.
// A policy object can exist even when only some algorithm overloads do.
pub fn configure(build: &mut cc::Build) {
    for policy in ["seq", "par", "par_unseq", "unseq"] {
        crate::probe(
            build,
            &format!("IC_POLICY_{}", policy.to_uppercase()),
            &format!("#include <execution>\nvoid f(){{ (void)std::execution::{policy}; }}"),
        );
    }
    for (key, body) in [
        ("IC_UTC_CLOCK", "(void)utc_clock::from_sys(sys_seconds{});"),
        ("IC_TAI_CLOCK", "(void)tai_clock::now();"),
        ("IC_GPS_CLOCK", "(void)gps_clock::now();"),
        (
            "IC_CLOCK_CAST",
            "(void)clock_cast<utc_clock>(sys_seconds{});",
        ),
        ("IC_TZDB", "(void)get_tzdb().locate_zone(\"UTC\");"),
        ("IC_ZONED", "(void)zoned_seconds{}.get_sys_time();"),
        ("IC_LEAP_INFO", "(void)get_leap_second_info(utc_seconds{});"),
        (
            "IC_CHRONO_PARSE",
            "istringstream s; year_month_day t; s >> parse(\"%F\", t);",
        ),
        (
            "IC_CHRONO_FROM_STREAM",
            "istringstream s; year_month_day t; from_stream(s,\"%F\", t);",
        ),
        (
            "IC_CHRONO_FROM_DURATION",
            "istringstream s; seconds t; from_stream(s,\"%T\", t);",
        ),
    ] {
        crate::probe(
            build,
            key,
            &format!(
                "#include <chrono>\n#include <sstream>\nusing namespace std;using namespace std::chrono;\nvoid f(){{ {body} }}"
            ),
        );
    }
    crate::probe(
        build,
        "IC_MONTH_WEEKDAY_LAST_FORMAT",
        r#"
#include <chrono>
#include <format>
using namespace std::chrono;
void f(){ auto s = std::format("{}", May/Tuesday[last]); }
"#,
    );
}
