#include "unit_test_support.h"
#include <cstdlib>
#include <ctime>
#include "geocal_time.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(geocal_time, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  Time t = Time::time_pgs(100.0);
  BOOST_CHECK_CLOSE(t.pgs(), 100.0, 1e-6);
  BOOST_CHECK_CLOSE((t + 200.0).pgs(), 100.0 + 200.0, 1e-6);
  BOOST_CHECK_CLOSE((t - 200.0).pgs(), 100.0 - 200.0, 1e-6);
  t = Time::time_gps(100.0);
  BOOST_CHECK_CLOSE(t.gps(), 100.0, 1e-6);
  Time t2 = t;
  t2 += 10;
  BOOST_CHECK(t < t2);
  BOOST_CHECK(t2 > t);
  BOOST_CHECK(t2 <= t2);
  BOOST_CHECK(t2 >= t2);
  BOOST_CHECK_CLOSE(t2 - t, 10.0, 1e-6);
  Time r = Time::parse_time("1996-07-03T04:13:57.987654Z");
  BOOST_CHECK_CLOSE(r.pgs(), 110520840.987654, 1e-6);
  r += 2.0 * 365 * 24 * 60 * 60; // This goes through a leapsecond
  BOOST_CHECK_EQUAL(r.to_string(), std::string("1998-07-03T04:13:56.987654Z"));

  // This example was extracted from the unit test for the vicar
  // proc sc2rpc.
  t = Time::time_acs(215077459.472);
  BOOST_CHECK_CLOSE(t.j2000(), 215077524.656, 1e-6);
  BOOST_CHECK_CLOSE(t.acs(), 215077459.472, 1e-6);

  // J2000 is the same system used the SPICE kernel, so make sure
  // these agree
  BOOST_CHECK_CLOSE(Time::time_j2000(1).et(), 1.0, 1e-6);
  BOOST_CHECK_CLOSE(Time::time_et(100).j2000(), 100.0, 1e-6);
}

BOOST_AUTO_TEST_CASE(time_with_derivative)
{
  AutoDerivative<double> tm(100.0, 0, 10);
  TimeWithDerivative t = TimeWithDerivative::time_pgs(tm);
  BOOST_CHECK_CLOSE(t.value().pgs(), 100.0, 1e-6);
  BOOST_CHECK_CLOSE((t + 200.0).value().pgs(), 100.0 + 200.0, 1e-6);
  BOOST_CHECK_CLOSE((t - 200.0).value().pgs(), 100.0 - 200.0, 1e-6);
  t = TimeWithDerivative::time_gps(tm);
  BOOST_CHECK_CLOSE(t.gps().value(), 100.0, 1e-6);
  TimeWithDerivative t2 = t;
  t2 += 10;
  BOOST_CHECK(t < t2);
  BOOST_CHECK(t2 > t);
  BOOST_CHECK(t2 <= t2);
  BOOST_CHECK(t2 >= t2);
  BOOST_CHECK_CLOSE((t2 - t).value(), 10.0, 1e-6);
}

BOOST_AUTO_TEST_CASE(unix_time_interface)
{
  // Even if we have a different toolkit available, good to test the
  // unix interface to make sure it is working.
  ToolkitTimeInterface* original_toolkit = Time::toolkit_time_interface;
  try {
    Time::toolkit_time_interface = Time::_unix_toolkit_time_interface;
    Time t = Time::time_pgs(100.0);
    BOOST_CHECK_CLOSE(t.pgs(), 100.0, 1e-6);
    BOOST_CHECK_CLOSE((t + 200.0).pgs(), 100.0 + 200.0, 1e-6);
    BOOST_CHECK_CLOSE((t - 200.0).pgs(), 100.0 - 200.0, 1e-6);
    t = Time::time_gps(100.0);
    BOOST_CHECK_CLOSE(t.gps(), 100.0, 1e-6);
    Time t2 = t;
    t2 += 10;
    BOOST_CHECK(t < t2);
    BOOST_CHECK(t2 > t);
    BOOST_CHECK(t2 <= t2);
    BOOST_CHECK(t2 >= t2);
    BOOST_CHECK_CLOSE(t2 - t, 10.0, 1e-6);
    Time r = Time::parse_time("1996-07-03T04:13:57.987654Z");
    BOOST_CHECK_CLOSE(r.pgs(), 110520840.987654, 1e-6);
    BOOST_CHECK_EQUAL(r.to_string(), "1996-07-03T04:13:57.987654Z");
    r += 2.0 * 365 * 24 * 60 * 60; // This goes through a leapsecond
    BOOST_CHECK_EQUAL(r.to_string(),
                      std::string("1998-07-03T04:13:56.987654Z"));
    // A fraction that rounds up to the next second carries into the
    // seconds (this printed 04:13:30.000000, one second early), and
    // through the minute and the day.
    Time r2 = Time::parse_time("1996-07-03T04:13:30Z");
    BOOST_CHECK_EQUAL((r2 + 0.9999996).to_string(),
                      "1996-07-03T04:13:31.000000Z");
    BOOST_CHECK_EQUAL((r2 + 0.9999994).to_string(),
                      "1996-07-03T04:13:30.999999Z");
    BOOST_CHECK_EQUAL(
        (Time::parse_time("1996-07-03T23:59:59Z") + 0.9999996).to_string(),
        "1996-07-04T00:00:00.000000Z");
    // A time of day that doesn't exist is an error.
    BOOST_CHECK_THROW(Time::parse_time("1996-07-03T25:13:30Z"), Exception);
    BOOST_CHECK_THROW(Time::parse_time("1996-07-03T04:61:30Z"), Exception);
    BOOST_CHECK_THROW(Time::parse_time("1996-07-03T04:13:61Z"), Exception);
  } catch(...) {
    Time::toolkit_time_interface = original_toolkit;
    throw;
  }
  Time::toolkit_time_interface = original_toolkit;
}

BOOST_AUTO_TEST_CASE(timing_test)
{
  Time t;
  for(int i = 0; i < 200000; ++i)
    t = Time::time_acs(215077459.472 + i);

  t = Time::time_acs(215077459.472);
  BOOST_CHECK_CLOSE(t.j2000(), 215077524.656, 1e-6);
  BOOST_CHECK_CLOSE(t.acs(), 215077459.472, 1e-6);
}

BOOST_AUTO_TEST_CASE(problem_time)
{
  // We encountered some times where str2et_c parsed slightly
  // incorrectly, because of minor rounding in going from et to pgs
  // time we have Time in. Have a unit test the illustrates the old
  // problem, which we've tried to fix by explicitly handling
  // fractional seconds separately.
  BOOST_CHECK_EQUAL(Time::parse_time("2015-01-24T20:43:46.428490Z").to_string(),
                    std::string("2015-01-24T20:43:46.428490Z"));
}

BOOST_AUTO_TEST_CASE(unix_time_interface_errors)
{
  ToolkitTimeInterface* original_toolkit = Time::toolkit_time_interface;
  Time::toolkit_time_interface = Time::_unix_toolkit_time_interface;
  try {
    // The unix interface only handles CCSDS format strings.
    BOOST_CHECK_THROW(Time::parse_time("July 3, 1996"), Exception);
    BOOST_CHECK_THROW(Time::parse_time("1996-07-03 04:13:57Z"), Exception);
    // And doesn't know about leapseconds before 1993.
    BOOST_CHECK_THROW(Time::parse_time("1990-01-01T00:00:00Z"), Exception);
    BOOST_CHECK_THROW(Time::time_pgs(-1e8).to_string(), Exception);
    // Whole seconds are printed with a zero fractional part
    BOOST_CHECK_EQUAL(Time::parse_time("1996-07-03T04:13:57Z").to_string(),
                      "1996-07-03T04:13:57.000000Z");
    // Dates that don't exist are an error.
    BOOST_CHECK_THROW(Time::parse_time("1996-02-30T00:00:00Z"), Exception);
    BOOST_CHECK_THROW(Time::parse_time("1996-13-01T00:00:00Z"), Exception);
    BOOST_CHECK_NO_THROW(Time::parse_time("1996-02-29T00:00:00Z"));
    // The local time zone doesn't matter (this used mktime, which works
    // in local time), including across daylight saving time.
    Time tw = Time::parse_time("2015-01-24T20:43:46.5Z");
    Time ts = Time::parse_time("2015-07-24T20:43:46.5Z");
    const char* tz = getenv("TZ");
    std::string tz_save = tz ? tz : "";
    setenv("TZ", "America/New_York", 1);
    tzset();
    BOOST_CHECK_CLOSE(Time::parse_time("2015-01-24T20:43:46.5Z").pgs(),
                      tw.pgs(), 1e-12);
    BOOST_CHECK_CLOSE(Time::parse_time("2015-07-24T20:43:46.5Z").pgs(),
                      ts.pgs(), 1e-12);
    BOOST_CHECK_EQUAL(ts.to_string(), "2015-07-24T20:43:46.500000Z");
    if(tz)
      setenv("TZ", tz_save.c_str(), 1);
    else
      unsetenv("TZ");
    tzset();
  } catch(...) {
    Time::toolkit_time_interface = original_toolkit;
    throw;
  }
  Time::toolkit_time_interface = original_toolkit;
}

BOOST_AUTO_TEST_CASE(unix_vs_default_toolkit)
{
  // Two independent implementations should agree. Dates are chosen
  // away from a leapsecond, see unix_leapsecond_table for that.
  ToolkitTimeInterface* original_toolkit = Time::toolkit_time_interface;
  std::vector<std::string> tstr = {
      "1996-07-03T04:13:57.250000Z", "2005-03-15T12:00:00.000000Z",
      "2016-12-20T00:00:00.000000Z", "2017-01-01T00:00:00.000000Z",
      "2021-06-01T01:02:03.123456Z"};
  std::vector<double> pgs_default;
  for(const std::string& s : tstr) {
    Time t = Time::parse_time(s);
    pgs_default.push_back(t.pgs());
    BOOST_CHECK_EQUAL(t.to_string(), s);
  }
  try {
    Time::toolkit_time_interface = Time::_unix_toolkit_time_interface;
    for(std::size_t i = 0; i < tstr.size(); ++i) {
      Time t = Time::parse_time(tstr[i]);
      BOOST_CHECK_CLOSE(t.pgs(), pgs_default[i], 1e-12);
      BOOST_CHECK_EQUAL(t.to_string(), tstr[i]);
    }
  } catch(...) {
    Time::toolkit_time_interface = original_toolkit;
    throw;
  }
  Time::toolkit_time_interface = original_toolkit;
}

// The UnixToolkitTimeInterface has a hardcoded table of leapseconds. Its
// times used to be built from 365 day years, so they drifted from the real
// dates (the 2016-12-31 leapsecond was placed around 2016-12-26).
BOOST_AUTO_TEST_CASE(unix_leapsecond_table)
{
  ToolkitTimeInterface* original_toolkit = Time::toolkit_time_interface;
  Time::toolkit_time_interface = Time::_unix_toolkit_time_interface;
  try {
    // Each of these days ends with a leapsecond (23:59:60), so the last
    // half second of the day and midnight are 1.5 s apart.
    for(std::string day :
        {"1993-06-30", "1994-06-30", "1995-12-31", "1997-06-30", "1998-12-31",
         "2005-12-31", "2008-12-31", "2012-06-30", "2015-06-30",
         "2016-12-31"}) {
      Time t1 = Time::parse_time(day + "T23:59:59.5Z");
      Time t2 = t1 + 0.5;
      // Midnight of the next day, found by adding a day and parsing
      Time tnext = Time::parse_time(day + "T00:00:00Z") + 86401.0;
      BOOST_CHECK_MESSAGE(fabs(tnext - t1 - 1.5) < 1e-8,
                          "Leapsecond at the end of " << day);
      // t2 is in the leapsecond itself, so not at midnight yet
      BOOST_CHECK(t2 < tnext);
    }
    // A day without a leapsecond
    BOOST_CHECK_CLOSE(Time::parse_time("2016-12-31T00:00:00Z") -
                          Time::parse_time("2016-12-30T23:59:59.5Z"),
                      0.5, 1e-8);
    // 10 leapseconds since 1993 by 2017, and round trip through a string
    Time t = Time::parse_time("2017-01-01T00:00:00Z");
    BOOST_CHECK_CLOSE(t.pgs(), 8766.0 * 86400 + 10, 1e-12);
    BOOST_CHECK_EQUAL(t.to_string(), "2017-01-01T00:00:00.000000Z");
    BOOST_CHECK_EQUAL(Time::parse_time("2016-12-31T12:34:56.25Z").to_string(),
                      "2016-12-31T12:34:56.250000Z");
  } catch(...) {
    Time::toolkit_time_interface = original_toolkit;
    throw;
  }
  Time::toolkit_time_interface = original_toolkit;
}

BOOST_AUTO_TEST_CASE(acs_and_et_round_trip)
{
  Time t = Time::parse_time("2012-03-04T05:06:07.5Z");
  BOOST_CHECK_CLOSE(Time::time_acs(t.acs()).pgs(), t.pgs(), 1e-10);
  BOOST_CHECK_CLOSE(Time::time_et(t.et()).pgs(), t.pgs(), 1e-10);
  // ACS time has no leapseconds, so 2000-01-01T12:00:00 UTC is 0
  BOOST_CHECK_SMALL(Time::parse_time("2000-01-01T12:00:00Z").acs(), 1e-6);
  BOOST_CHECK_CLOSE(Time::parse_time("2000-01-02T12:00:00Z").acs(), 86400.0,
                    1e-8);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<Time> tm(new Time(Time::time_pgs(100.0)));
  std::string d = serialize_write_string(tm);
  if(false)
    std::cerr << d;
  std::shared_ptr<Time> tmr = serialize_read_string<Time>(d);
  BOOST_CHECK_CLOSE(tmr->pgs(), 100.0, 1e-6);
}

BOOST_AUTO_TEST_CASE(serialization_decimal_comma_locale)
{
  // An archive is the same whatever the C++ global locale: Boost's XML
  // archive formats and parses numbers in its stream's locale, so a
  // program with a decimal comma locale wrote "1,005e+02" and couldn't read
  // an ordinary archive (found by cxx-python-skeleton's locale CI
  // configuration).
  if(!have_serialize_supported())
    return;
  std::shared_ptr<Time> tm(new Time(Time::time_pgs(100.5)));
  std::string d = serialize_write_string(tm);
  GlobalDecimalCommaLocale comma_locale;
  BOOST_CHECK_EQUAL(serialize_write_string(tm), d);
  std::shared_ptr<Time> tmr = serialize_read_string<Time>(d);
  BOOST_CHECK_CLOSE(tmr->pgs(), 100.5, 1e-6);
}

BOOST_AUTO_TEST_CASE(serialization_time_with_derivative)
{
  if(!have_serialize_supported())
    return;
  AutoDerivative<double> tmval(100.0, 0, 10);
  std::shared_ptr<TimeWithDerivative> tm(
      new TimeWithDerivative(TimeWithDerivative::time_pgs(tmval)));
  std::string d = serialize_write_string(tm);
  if(false)
    std::cerr << d;
  std::shared_ptr<TimeWithDerivative> tmr =
      serialize_read_string<TimeWithDerivative>(d);
  BOOST_CHECK_CLOSE(tmr->value().pgs(), 100.0, 1e-6);
}

BOOST_AUTO_TEST_CASE(unix_time_after_2061)
{
  // P16 S5: unix_time went through int, which overflows 2^31 s after
  // 1993 (2061)
  Time t = Time::parse_time("2100-01-01T00:00:00Z");
  BOOST_CHECK_EQUAL(static_cast<double>(t.unix_time()),
                    round(t.unix_time_double()));
  BOOST_CHECK(t.unix_time() > 4000000000LL);
  Time t2 = Time::time_unix(1000000000.0);
  BOOST_CHECK_EQUAL(static_cast<long long>(t2.unix_time()), 1000000000LL);
}

BOOST_AUTO_TEST_SUITE_END()
