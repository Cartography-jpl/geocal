#include "geocal_build_config.h"
#include "geocal_time.h"
#include "geocal_serialize_support.h"
#ifdef HAVE_SPICE
#include "spice_helper.h"
extern "C" {
#include "SpiceUsr.h"
}
#endif
#ifdef HAVE_SDP
#include "sdp_helper.h"
#endif
#include "string_to_number.h"
#include <regex>
#include <chrono>
#include <format>
#include "geocal_serialize_support.h"
#include <array>
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void Time::serialize(Archive& ar, const unsigned int UNUSED(version))
{
  GEOCAL_GENERIC_BASE(Time);
  ar& GEOCAL_NVP_(time_pgs);
}

template<class Archive>
void TimeWithDerivative::serialize(Archive& ar,
                                   const unsigned int UNUSED(version))
{
  GEOCAL_GENERIC_BASE(TimeWithDerivative);
  ar& GEOCAL_NVP_(time_pgs);
}

GEOCAL_IMPLEMENT(Time);
GEOCAL_IMPLEMENT(TimeWithDerivative);
#endif

const Time Time::min_valid_time = Time::time_pgs(-1009843218.0);
const Time Time::max_valid_time = Time::time_pgs(252676368006.0);

namespace {
//-----------------------------------------------------------------------
/// Seconds since 1970-01-01T00:00:00 UTC of a UTC calendar time, not
/// counting leapseconds (so Unix time). Hours, minutes and seconds out
/// of their usual range just add on (so 23:59:60 is the next day's
/// 00:00:00), but the date must be a valid one.
//-----------------------------------------------------------------------

double utc_to_unix(int Year, int Month, int Day, int Hour, int Minute,
                   double Second)
{
  using namespace std::chrono;
  year_month_day ymd{year(Year), month(static_cast<unsigned>(Month)),
                     day(static_cast<unsigned>(Day))};
  if(!ymd.ok())
    throw Exception(
        std::format("Invalid date {:04d}-{:02d}-{:02d}", Year, Month, Day));
  return duration<double>(sys_days(ymd).time_since_epoch()).count() +
         Hour * 3600.0 + Minute * 60.0 + Second;
}

//-----------------------------------------------------------------------
/// Unix time (see utc_to_unix) of a CCSDS time string,
/// "YYYY-MM-DDThh:mm:ss[.ffff]Z". Returns false if the string isn't in
/// that format.
//-----------------------------------------------------------------------

bool ccsds_to_unix(const std::string& Time_string, double& Unix_time)
{
  std::smatch m;
  if(!std::regex_match(Time_string, m,
                       std::regex("(\\d{4})-(\\d{2})-(\\d{2})T(\\d{2}):("
                                  "\\d{2}):(\\d{2}(\\.\\d+)?)Z")))
    return false;
  int hour = string_to<int>(m[4].str());
  int minute = string_to<int>(m[5].str());
  double second = string_to<double>(m[6].str());
  // A second of 60 is a leap second.
  if(hour > 23 || minute > 59 || second >= 61)
    throw Exception("Invalid time of day in \"" + Time_string + "\"");
  Unix_time =
      utc_to_unix(string_to<int>(m[1].str()), string_to<int>(m[2].str()),
                  string_to<int>(m[3].str()), hour, minute, second);
  return true;
}

//-----------------------------------------------------------------------
/// "YYYY-MM-DDThh:mm:ss" (no "Z") for a whole number of Unix seconds.
//-----------------------------------------------------------------------

std::string unix_to_utc_string(long long Unix_time)
{
  using namespace std::chrono;
  return std::format("{:%FT%T}", sys_seconds(seconds(Unix_time)));
}

#ifndef HAVE_SPICE
// 2000-01-01T12:00:00 UTC, the ACS epoch.
const double acs_epoch_unix = utc_to_unix(2000, 1, 1, 12, 0, 0.0);
#endif
} // namespace

/****************************************************************/ /**
  Unix version
*******************************************************************/
class UnixToolkitTimeInterface : public ToolkitTimeInterface {
public:
  UnixToolkitTimeInterface()
  {
    // This is a hardcoded leapseconds file, used in converting to and
    // from CCSDS strings. This is only going forward from 1993, I
    // suppose we could extend this backwards if we ever need that
    // (but at that point we should really just be using SDP or SPICE).
    //
    // leapsecond_table maps the time a leapsecond takes effect (seconds
    // since 1993-01-01, not counting leapseconds, so whole days) to the
    // number of leapseconds since 1993 from then on. Each date is the last
    // day before the leapsecond.
    using namespace std::chrono;
    const sys_days epoch = year(1993) / January / 1;
    int count = 0;
    leapsecond_table[0.0] = 0;
    for(year_month_day d :
        {year(1993) / June / 30, year(1994) / June / 30,
         year(1995) / December / 31, year(1997) / June / 30,
         year(1998) / December / 31, year(2005) / December / 31,
         year(2008) / December / 31, year(2012) / June / 30,
         year(2015) / June / 30, year(2016) / December / 31}) {
      double t = duration<double>(sys_days(d) + days(1) - epoch).count();
      leapsecond_table[t] = ++count;
    }
    // unleapsecond_table is the same, with the time counting leapseconds.
    for(auto& i : leapsecond_table)
      unleapsecond_table[i.first + i.second] = i.second;
  }
  Time parse_time(const std::string Time_string) const override
  {
    // Only handle CCSDS time format.
    double unix_time;
    if(!ccsds_to_unix(Time_string, unix_time)) {
      Exception e;
      e << "The UnixToolkitTimeInterface is limited to only parsing CCSDS "
           "format time strings. The string \""
        << Time_string
        << "\" does not match this format. If you need better parsing, use one "
           "of the other time toolkits (e.g, SPICE or SDP toolkit";
      throw e;
    }
    Time res = Time::time_unix(unix_time);
    if(res.pgs() < 0)
      throw Exception("We can't handle leapseconds before 1993. If you need "
                      "earlier dates, install one of the other time toolkits");
    res += number_leapsecond(leapsecond_table, res.pgs());
    return res;
  }
  std::string to_string(const Time& T) const override
  {
    if(T.pgs() < 0)
      throw Exception("We can't handle leapseconds before 1993. If you need "
                      "earlier dates, install one of the other time toolkits");
    Time tadjust = T;
    tadjust -= number_leapsecond(unleapsecond_table, tadjust.pgs());
    // Round to microseconds first, then split into whole seconds and
    // the fraction. (Formatting the fraction on its own printed a time
    // one second early when the fraction rounded up to 1.000000.)
    long long usec = std::llround(tadjust.unix_time_double() * 1e6);
    long long sec = usec / 1000000;
    usec -= sec * 1000000;
    if(usec < 0) {
      usec += 1000000;
      --sec;
    }
    return std::format("{}.{:06d}Z", unix_to_utc_string(sec), usec);
  }
private:
  // Number of leapseconds in effect at time T: the value of the last entry
  // at or before T.
  static int number_leapsecond(const std::map<double, int>& Table, double T)
  {
    auto i = Table.upper_bound(T);
    return (i == Table.begin() ? 0 : std::prev(i)->second);
  }
  std::map<double, int> leapsecond_table;
  std::map<double, int> unleapsecond_table;
};

//-----------------------------------------------------------------------
/// Return time from a given SCLK (spacecraft clock string).
//-----------------------------------------------------------------------

Time Time::time_sclk([[maybe_unused]] const std::string& Sclk,
                     [[maybe_unused]] const std::string& Spacecraft_name)
{
#ifdef HAVE_SPICE
  auto lck = SpiceHelper::spice_lock();
  SpiceHelper::spice_setup();
  double et;
  scs2e_c(SpiceHelper::name_to_body(Spacecraft_name), Sclk.c_str(), &et);
  SpiceHelper::spice_error_check();
  return Time::time_et(et);
#else
  throw Exception("Need to have SPICE toolkit to convert from SCLK time");
#endif
}

//-----------------------------------------------------------------------
/// Return SCLK (spacecraft clock string) for the given time.
//-----------------------------------------------------------------------

std::string
Time::sclk([[maybe_unused]] const std::string& Spacecraft_name) const
{
#ifdef HAVE_SPICE
  auto lck = SpiceHelper::spice_lock();
  SpiceHelper::spice_setup();
  std::array<char, 1000> buffer{};
  sce2s_c(SpiceHelper::name_to_body(Spacecraft_name), et(), 1000,
          buffer.data());
  SpiceHelper::spice_error_check();
  return std::string(buffer.data());
#else
  throw Exception("Need to have SPICE toolkit to convert to SCLK time");
#endif
}

//-----------------------------------------------------------------------
/// Return time from given SPICE ET time.
//-----------------------------------------------------------------------

Time Time::time_et([[maybe_unused]] double et)
{
#ifdef HAVE_SPICE
  return SpiceHelper::et_to_geocal(et);
#else
  throw Exception("Need to have SPICE toolkit to convert from SPICE ET time");
#endif
}

//-----------------------------------------------------------------------
/// Return time from ACS time.
///
/// ACS time is an odd time system. It is measured in UTC
/// seconds from a particular epoch. The choice of UTC seconds means
/// that this cannot correctly handle times that occur during a
/// leapsecond, by definition the UTC time before and after a
/// leapsecond is the same. The epoch is noon January, 1 2000 in UTC.
/// Note that this is 64.184 seconds different from terrestrial time J2000.
//-----------------------------------------------------------------------

Time Time::time_acs(double acs_time)
{
#ifdef HAVE_SPICE
  auto lck = SpiceHelper::spice_lock();
  SpiceHelper::spice_setup();
  double delta;
  deltet_c(acs_time, "UTC", &delta);
  SpiceHelper::spice_error_check();
  return Time::time_et(acs_time + delta);
#else
  // Much slower implementation. We need to add acs_time to January 1,
  // 2000 but *without* including leapseconds, which Unix time does.
  int acs_time_int = static_cast<int>(floor(acs_time));
  double acs_time_frac = acs_time - acs_time_int;
  return Time::parse_time(
             unix_to_utc_string(static_cast<long long>(acs_epoch_unix) +
                                acs_time_int) +
             "Z") +
         acs_time_frac;
#endif
}

//-----------------------------------------------------------------------
/// Give ACS time.
//-----------------------------------------------------------------------

double Time::acs() const
{
#ifdef HAVE_SPICE
  auto lck = SpiceHelper::spice_lock();
  SpiceHelper::spice_setup();
  double t = et();
  double delta;
  deltet_c(t, "ET", &delta);
  SpiceHelper::spice_error_check();
  return t - delta;
#else
  // Much slower implementation. Take advantage of the fact that a
  // difference in Unix time does not include leapseconds.
  double unix_time;
  if(!ccsds_to_unix(to_string(), unix_time))
    throw Exception("Time::acs needs a CCSDS time string, got " + to_string());
  return unix_time - acs_epoch_unix;
#endif
}

//-----------------------------------------------------------------------
/// Give time as SPICE ET time.
//-----------------------------------------------------------------------

double Time::et() const
{
#ifdef HAVE_SPICE
  return SpiceHelper::geocal_to_et(*this);
#else
  throw Exception("Need to have SPICE toolkit to convert to SPICE ET time");
#endif
}

#ifdef HAVE_SPICE
ToolkitTimeInterface* Time::toolkit_time_interface =
    new SpiceToolkitTimeInterface();
#else
#ifdef HAVE_SDP
ToolkitTimeInterface* Time::toolkit_time_interface =
    new SdpToolkitTimeInterface();
#else
ToolkitTimeInterface* Time::toolkit_time_interface =
    new UnixToolkitTimeInterface();
#endif
#endif
// This is just used by the unit test, so we can always
// test the default unix case.
ToolkitTimeInterface* Time::_unix_toolkit_time_interface =
    new UnixToolkitTimeInterface();
