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
#include "boost/date_time/posix_time/posix_time.hpp"
#include <boost/lexical_cast.hpp>
#include <regex>
#include <chrono>
#include <boost/foreach.hpp>
#include "geocal_serialize_support.h"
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

    // Unix epoch in std::time_t.
    tm t{};
    t.tm_sec = 0;
    t.tm_min = 0;
    t.tm_hour = 0;
    t.tm_mday = 1;
    t.tm_mon = 0;
    t.tm_year = 70;
    t.tm_wday = 0;
    t.tm_yday = 0;
    t.tm_isdst = 0;
    unix_ep = mktime(&t);
  }
  Time parse_time(const std::string Time_string) const override
  {
    using namespace boost::posix_time;
    // Only handle CCSDS time format.
    std::smatch m;
    if(!std::regex_match(Time_string, m,
                         std::regex("(\\d{4})-(\\d{2})-(\\d{2})T(\\d{2}):("
                                    "\\d{2}):(\\d{2}(\\.\\d+)?)Z"))) {
      Exception e;
      e << "The UnixToolkitTimeInterface is limited to only parsing CCSDS "
           "format time strings. The string \""
        << Time_string
        << "\" does not match this format. If you need better parsing, use one "
           "of the other time toolkits (e.g, SPICE or SDP toolkit";
      throw e;
    }
    double sec_d = boost::lexical_cast<double>(m[6].str());
    int sec_i = static_cast<int>(floor(sec_d));
    double frac_sec = sec_d - sec_i;
    tm t{};
    t.tm_sec = sec_i;
    t.tm_min = boost::lexical_cast<double>(m[5].str());
    t.tm_hour = boost::lexical_cast<double>(m[4].str());
    t.tm_mday = boost::lexical_cast<double>(m[3].str());
    // tm_mon is 0 based, and tm_year is years since 1900
    t.tm_mon = boost::lexical_cast<int>(m[2].str()) - 1;
    t.tm_year = boost::lexical_cast<int>(m[1].str()) - 1900;
    t.tm_wday = 0;
    t.tm_yday = 0;
    t.tm_isdst = 0;
    std::time_t r = mktime(&t);
    Time res = Time::time_unix(r - unix_ep + frac_sec);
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
    using namespace boost::posix_time;
    Time tadjust = T;
    tadjust -= number_leapsecond(unleapsecond_table, tadjust.pgs());
    // Doesn't handle fractional seconds, so we add that in.
    double frac_sec =
        tadjust.unix_time_double() - floor(tadjust.unix_time_double());
    ptime t = from_time_t(
        static_cast<std::time_t>(floor(tadjust.unix_time_double())));
    std::string res = to_iso_extended_string(t);
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(6) << frac_sec;
    std::smatch m;
    std::string ssstr = ss.str();
    if(std::regex_search(ssstr, m, std::regex("(\\.\\d+)")))
      res += m[1].str();
    else
      res += ".000000";
    return res + "Z";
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
  // Unix epoch. This accounts for any handling of time zone information.
  std::time_t unix_ep;
};

//-----------------------------------------------------------------------
/// Return time from a given SCLK (spacecraft clock string).
//-----------------------------------------------------------------------

Time Time::time_sclk(const std::string& Sclk,
                     const std::string& Spacecraft_name)
{
#ifdef HAVE_SPICE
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

std::string Time::sclk(const std::string& Spacecraft_name)
{
#ifdef HAVE_SPICE
  SpiceHelper::spice_setup();
  char buffer[1000];
  sce2s_c(SpiceHelper::name_to_body(Spacecraft_name), et(), 1000, buffer);
  SpiceHelper::spice_error_check();
  return std::string(buffer);
#else
  throw Exception("Need to have SPICE toolkit to convert to SCLK time");
#endif
}

//-----------------------------------------------------------------------
/// Return time from given SPICE ET time.
//-----------------------------------------------------------------------

Time Time::time_et(double et)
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
  SpiceHelper::spice_setup();
  double delta;
  deltet_c(acs_time, "UTC", &delta);
  return Time::time_et(acs_time + delta);
#else
  // Much slower implementation
  using namespace boost::posix_time;
  using namespace boost::gregorian;
  // We need to add acs_time to January 1, 2000 but *without*
  // including leapseconds. We take advantage of the fact that boost
  // ptime does this.

  int acs_time_int = (int)floor(acs_time);
  double acs_time_frac = acs_time - acs_time_int;
  ptime epoch(date(2000, Jan, 1), hours(12));
  return Time::parse_time(
             to_iso_extended_string(epoch + seconds(acs_time_int))) +
         acs_time_frac;
#endif
}

//-----------------------------------------------------------------------
/// Give ACS time.
//-----------------------------------------------------------------------

double Time::acs() const
{
#ifdef HAVE_SPICE
  SpiceHelper::spice_setup();
  double t = et();
  double delta;
  deltet_c(t, "ET", &delta);
  return t - delta;
#else
  // Much slower implementation
  using namespace boost::posix_time;
  using namespace boost::gregorian;

  // Take advantage of the fact that difference in ptime does not
  // include leapseconds.
  std::string tstring = std::regex_replace(
      to_string(),
      std::regex("(\\d{4}-\\d{2}-\\d{2})T(\\d{2}:\\d{2}:\\d{2}(\\.\\d+)?)Z"),
      "$1 $2");
  ptime t = time_from_string(tstring);
  ptime epoch(date(2000, Jan, 1), hours(12));
  time_duration td = t - epoch;
  return td.total_nanoseconds() * 1e-9;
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
