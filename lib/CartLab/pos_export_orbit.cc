#include "pos_export_orbit.h"
#include "locale_number.h"
#include "aircraft_orbit_data.h"
#include "geocal_serialize_support.h"
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <vector>
#include <boost/regex.hpp>
#include <boost/exception/diagnostic_information.hpp> 
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void PosExportOrbit::save(Archive & ar, const unsigned int version) const
{
  GEOCAL_GENERIC_BASE(PosExportOrbit);
  ar & GEOCAL_NVP(fname) & GEOCAL_NVP_(file_epoch);
}

template<class Archive>
void PosExportOrbit::load(Archive & ar, const unsigned int version)
{
  GEOCAL_GENERIC_BASE(PosExportOrbit);
  ar & GEOCAL_NVP(fname) & GEOCAL_NVP_(file_epoch);
  init(fname, file_epoch_);
}

GEOCAL_SPLIT_IMPLEMENT(PosExportOrbit);
#endif

//-----------------------------------------------------------------------
/// Read the given text file. Note that the time in the Applanix file
/// is in GPS seconds of the week, but the actual week isn't in the
/// file. This means we need to pass in the Epoch that the times are
/// relative to.
//-----------------------------------------------------------------------

PosExportOrbit::PosExportOrbit(const std::string& Fname, const Time& Epoch)
{
  init(Fname, Epoch);
}

void PosExportOrbit::init(const std::string& Fname, const Time& Epoch)
{
  fname = Fname;
  file_epoch_ = Epoch;
  std::ifstream in(Fname.c_str());
  // Without this a missing file gives an infinite loop below, because eof
  // is never set on a stream that failed to open.
  if(!in.good())
    throw Exception("Trouble opening file " + Fname);
  in.exceptions(std::ios_base::badbit);
  bool first_line = false;
  std::string ln;
  while(!first_line && !in.eof()) {
    // Look for first line that has all numbers. This skips the text
    // header.
    getline(in, ln);
    if(boost::regex_search(ln, boost::regex("\\d")) &&
       !(boost::regex_search(ln, boost::regex("[[:alpha:]]"))))
    first_line = boost::regex_search(ln, boost::regex("\\d")) &&
      !(boost::regex_search(ln, boost::regex("[[:alpha:]]")));
  }
  // Read every data line once (geocal 2.0 Phase 10 finding 7: the first
  // line was processed twice, giving the first point a velocity of 0/0).
  // The loop also reads a last line that has no newline after it.
  std::vector<Point> pt;
  if(first_line)
    pt.push_back(parse_line(Epoch, ln));
  while(getline(in, ln))
    if(boost::regex_search(ln, boost::regex("\\d")))
      pt.push_back(parse_line(Epoch, ln));
  // The velocity of each point is from the interval before it, and the
  // first point's from the interval after it. A file with one point
  // has no velocity, so it is zero.
  for(std::size_t i = 0; i < pt.size(); ++i) {
    if(pt.size() == 1) {
      boost::array<double, 3> vel = {{0.0, 0.0, 0.0}};
      orbit_data_map[pt[i].t] = boost::shared_ptr<QuaternionOrbitData>
	(new AircraftOrbitData(pt[i].t, pt[i].pos, vel, pt[i].roll,
			       pt[i].pitch, pt[i].heading));
      continue;
    }
    const Point& other = (i == 0 ? pt[1] : pt[i - 1]);
    if(other.t - pt[i].t == 0.0) {
      Exception e;
      e << "Two points at the same time " << pt[i].t << " in " << Fname;
      throw e;
    }
    orbit_data_map[pt[i].t] = boost::shared_ptr<QuaternionOrbitData>
      (new AircraftOrbitData(pt[i].t, pt[i].pos, other.t, other.pos,
			     pt[i].roll, pt[i].pitch, pt[i].heading));
  }
  initialize();
}

//-----------------------------------------------------------------------
/// Read one line of data: the time, position and attitude of a point.
//-----------------------------------------------------------------------

PosExportOrbit::Point PosExportOrbit::parse_line(const Time& Epoch,
						 const std::string& ln)
{
  double tm, lat, lon, h, roll, pitch, heading;
  double trash __attribute__((unused));
  // Nothing wrong with the following code, but on Mac 10.6 code that
  // uses istringstream or ostringstream fails when called through
  // Ruby. I have no idea why, I've tried tracking the reason down but
  // without success. In any case, this is easy enough to rewrite
  // using C strod.

  // std::istringstream in(ln);
  // in.exceptions(std::ios_base::badbit|std::ios_base::failbit|
  // 		std::ios_base::eofbit);
  // in >> tm >> trash >> trash >> trash >> trash >> lat >> lon >> h >> roll 
  //    >> pitch >> heading;

  // c_strtod rather than strtod, which follows the process's locale.
  const char* sptr = ln.c_str();
  tm = c_strtod(sptr, &sptr);
  trash = c_strtod(sptr, &sptr);
  trash = c_strtod(sptr, &sptr);
  trash = c_strtod(sptr, &sptr);
  trash = c_strtod(sptr, &sptr);
  lat = c_strtod(sptr, &sptr);
  lon = c_strtod(sptr, &sptr);
  h = c_strtod(sptr, &sptr);
  roll = c_strtod(sptr, &sptr);
  pitch = c_strtod(sptr, &sptr);
  heading = c_strtod(sptr, &sptr);
  Point res;
  res.t = Epoch + tm;
  res.pos = Geodetic(lat, lon, h);
  res.roll = roll;
  res.pitch = pitch;
  res.heading = heading;
  return res;
}

//-----------------------------------------------------------------------
/// Return the AircraftOrbitData closest to a given Time. This doesn't
/// interpolate, it just return the data point in the file closest to
/// the given time.
//-----------------------------------------------------------------------

const AircraftOrbitData& 
PosExportOrbit::aircraft_orbit_data(const Time& T) const
{
  range_check(T, min_time(), max_time());
  time_map::const_iterator i = orbit_data_map.lower_bound(T);
  // Really do want "!= 0.0" rather than comparing with a
  // tolerance. This it to handle the edge case when T is exactly the
  // min_time().
  if(i->first - T != 0.0) {
    double tdiff1 = fabs((i->first - T));
    --i;
    double tdiff2 = fabs((i->first - T));
    if(tdiff1 < tdiff2)
      ++i;
  }
  return *(dynamic_cast<const AircraftOrbitData*>(i->second.get()));
}

