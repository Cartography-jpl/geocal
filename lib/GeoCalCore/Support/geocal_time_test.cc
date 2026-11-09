#include "unit_test_support.h"
#include <cstdlib>
#include "geocal_time.h"
#include "boost/date_time/posix_time/posix_time.hpp"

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

// The UnixToolkitTimeInterface has a hardcoded table of leapseconds, but
// the times are built from 365 day years, so they drift from the real
// dates (the 2016-12-31 leapsecond is placed around 2016-12-26). Right
// near a leapsecond the unix toolkit is then off by a second.
BOOST_AUTO_TEST_CASE(unix_leapsecond_table,
                     *boost::unit_test::expected_failures(1))
{
  ToolkitTimeInterface* original_toolkit = Time::toolkit_time_interface;
  // 2016-12-31T23:59:60 is a leapsecond, so these are 1.5 s apart.
  Time::toolkit_time_interface = Time::_unix_toolkit_time_interface;
  double d = 0;
  try {
    d = Time::parse_time("2017-01-01T00:00:00Z") -
        Time::parse_time("2016-12-31T23:59:59.5Z");
  } catch(...) {
    Time::toolkit_time_interface = original_toolkit;
    throw;
  }
  Time::toolkit_time_interface = original_toolkit;
  BOOST_CHECK_CLOSE(d, 1.5, 1e-8);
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
  boost::shared_ptr<Time> tm(new Time(Time::time_pgs(100.0)));
  std::string d = serialize_write_string(tm);
  if(false)
    std::cerr << d;
  boost::shared_ptr<Time> tmr = serialize_read_string<Time>(d);
  BOOST_CHECK_CLOSE(tmr->pgs(), 100.0, 1e-6);
}

BOOST_AUTO_TEST_CASE(serialization_time_with_derivative)
{
  if(!have_serialize_supported())
    return;
  AutoDerivative<double> tmval(100.0, 0, 10);
  boost::shared_ptr<TimeWithDerivative> tm(
      new TimeWithDerivative(TimeWithDerivative::time_pgs(tmval)));
  std::string d = serialize_write_string(tm);
  if(false)
    std::cerr << d;
  boost::shared_ptr<TimeWithDerivative> tmr =
      serialize_read_string<TimeWithDerivative>(d);
  BOOST_CHECK_CLOSE(tmr->value().pgs(), 100.0, 1e-6);
}

BOOST_AUTO_TEST_SUITE_END()
