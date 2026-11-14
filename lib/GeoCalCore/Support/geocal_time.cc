#include "geocal_config.h"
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
#include <boost/regex.hpp>
#include <boost/foreach.hpp>
#include <cmath>
#include <cstdio>
#include <ctime>
#include "geocal_serialize_support.h"
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void Time::serialize(Archive & ar, const unsigned int UNUSED(version))
{
  GEOCAL_GENERIC_BASE(Time);
  ar & GEOCAL_NVP_(time_pgs);
}

template<class Archive>
void TimeWithDerivative::serialize(Archive & ar, const unsigned int UNUSED(version))
{
  GEOCAL_GENERIC_BASE(TimeWithDerivative);
  ar & GEOCAL_NVP_(time_pgs);
}

GEOCAL_IMPLEMENT(Time);
GEOCAL_IMPLEMENT(TimeWithDerivative);
#endif

const Time Time::min_valid_time = Time::time_pgs(-1009843218.0);
const Time Time::max_valid_time = Time::time_pgs(252676368006.0);

/****************************************************************//**
  Unix version
*******************************************************************/
class UnixToolkitTimeInterface : public ToolkitTimeInterface {
public:
  UnixToolkitTimeInterface()
  {
    // This is a hardcoded leapseconds file, used in converting to and
    // from CCSDS strings. This is only going forward from 1993, I
    // suppose we could extend this backwards if we ever need that
    // (but at that point we should really just be using SDP or SPICE)
    //
    // leapsecond_table maps the time a leapsecond takes effect (seconds
    // since 1993-01-01, not counting leapseconds, so whole days) to the
    // number of leapseconds since 1993 from then on. Each date is the last
    // day before the leapsecond. (These used to be built from 365 day
    // years, so they drifted from the real dates.)
    using boost::gregorian::date;
    const date epoch(1993, 1, 1);
    const date ldays[] = {
      date(1993, 6, 30), date(1994, 6, 30), date(1995, 12, 31),
      date(1997, 6, 30), date(1998, 12, 31), date(2005, 12, 31),
      date(2008, 12, 31), date(2012, 6, 30), date(2015, 6, 30),
      date(2016, 12, 31)};
    int count = 0;
    leapsecond_table[0.0] = 0;
    for(const date& d : ldays) {
      double t = ((d - epoch).days() + 1) * 86400.0;
      leapsecond_table[t] = ++count;
    }
    // unleapsecond_table is the same, with the time counting leapseconds.
    typedef std::pair<double, int> ptype;
    BOOST_FOREACH(ptype i, leapsecond_table) {
      unleapsecond_table[i.first + i.second] = i.second;
    }
  }
  virtual ~UnixToolkitTimeInterface() {}
  virtual Time parse_time(const std::string Time_string) const
  {
    using namespace boost::posix_time;
    // Only handle CCSDS time format.
    boost::smatch m;
    if(!boost::regex_match(Time_string, m,
     boost::regex("(\\d{4})-(\\d{2})-(\\d{2})T(\\d{2}):(\\d{2}):(\\d{2}(\\.\\d+)?)Z"))) {
      Exception e;
      e << "The UnixToolkitTimeInterface is limited to only parsing CCSDS format time strings. The string \"" << Time_string << "\" does not match this format. If you need better parsing, use one of the other time toolkits (e.g, SPICE or SDP toolkit";
      throw e;
    }
    double sec_d = boost::lexical_cast<double>(m[6]);
    int sec_i = (int) floor(sec_d);
    double frac_sec = sec_d - sec_i;
    int hour = boost::lexical_cast<int>(m[4]);
    int minute = boost::lexical_cast<int>(m[5]);
    // A second of 60 is a leap second.
    if(hour > 23 || minute > 59 || sec_d >= 61)
      throw Exception("Invalid time of day in \"" + Time_string + "\"");
    tm t;
    t.tm_sec = sec_i;
    t.tm_min = minute;
    t.tm_hour = hour;
    t.tm_mday = boost::lexical_cast<double>(m[3]);
    // tm_mon is 0 based, and tm_year is years since 1900
    t.tm_mon = boost::lexical_cast<int>(m[2]) - 1;
    t.tm_year = boost::lexical_cast<int>(m[1]) - 1900;
    t.tm_wday = 0;
    t.tm_yday = 0;
    t.tm_isdst = 0;
    // timegm, not mktime: this is UTC, and the local time zone must not
    // take part.
    // timegm normalizes a date that doesn't exist (February 30 becomes
    // March 1), in place; that is an error here.
    tm requested = t;
    std::time_t r = timegm(&t);
    if(requested.tm_mday != t.tm_mday || requested.tm_mon != t.tm_mon ||
       requested.tm_year != t.tm_year)
      throw Exception("Invalid date in \"" + Time_string + "\"");
    Time res = Time::time_unix(r + frac_sec);
    if(res.pgs() < 0)
      throw Exception("We can't handle leapseconds before 1993. If you need earlier dates, install one of the other time toolkits");
    res += number_leapsecond(leapsecond_table, res.pgs());
    return res;
  }
  virtual std::string to_string(const Time& T) const
  {
    if(T.pgs() < 0)
      throw Exception("We can't handle leapseconds before 1993. If you need earlier dates, install one of the other time toolkits");
    using namespace boost::posix_time;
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
    ptime t = from_time_t(static_cast<std::time_t>(sec));
    // Room for any long long (usec is in [0, 1000000), but the compiler
    // can't tell).
    char buf[32];
    snprintf(buf, sizeof(buf), ".%06lldZ", usec);
    return to_iso_extended_string(t) + buf;
  }
private:
  // Number of leapseconds in effect at time T: the value of the last entry
  // at or before T.
  static int number_leapsecond(const std::map<double, int>& Table, double T)
  {
    std::map<double, int>::const_iterator i = Table.upper_bound(T);
    return (i == Table.begin() ? 0 : std::prev(i)->second);
  }
  std::map<double, int> leapsecond_table;
  std::map<double, int> unleapsecond_table;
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
  scs2e_c(SpiceHelper::name_to_body(Spacecraft_name),
	  Sclk.c_str(), &et);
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
  sce2s_c(SpiceHelper::name_to_body(Spacecraft_name),
	  et(), 1000, buffer);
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
  
  int acs_time_int = (int) floor(acs_time);
  double acs_time_frac = acs_time - acs_time_int;
  ptime epoch(date(2000, Jan, 1), hours(12));
  return Time::parse_time(to_iso_extended_string(epoch + seconds(acs_time_int)) + "Z")
			  + acs_time_frac;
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
  std::string tstring = 
    boost::regex_replace(to_string(), 
     boost::regex("(\\d{4}-\\d{2}-\\d{2})T(\\d{2}:\\d{2}:\\d{2}(\\.\\d+)?)Z"), 
			 "\\1 \\2");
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
