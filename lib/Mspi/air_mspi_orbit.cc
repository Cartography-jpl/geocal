#include "air_mspi_orbit.h"
#include <memory>
#include "ostream_pad.h"
#include "constant.h"
#include "aircraft_orbit_data.h"
#include "geocal_serialize_support.h"
#include "ecr.h"
#include <utility>
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void AirMspiOrbit::save(Archive& ar,
                        [[maybe_unused]] const unsigned int version) const
{
  // The name to write for this archive (ArchivePath::save_name).
  std::string file_name = file_name_.save_name();
  ar& GEOCAL_BASE_OBJECT_NVP(Orbit) & GEOCAL_NVP(file_name) &
      GEOCAL_NVP(tile_number_line) & GEOCAL_NVP_(datum) &
      GEOCAL_NVP2("gimbal", gimbal_) & GEOCAL_NVP_(vdef) & GEOCAL_NVP_(tspace) &
      GEOCAL_NVP(old_format);
}

template<class Archive>
void AirMspiOrbit::load(Archive& ar,
                        [[maybe_unused]] const unsigned int version)
{
  std::string file_name;
  ar& GEOCAL_BASE_OBJECT_NVP(Orbit) & GEOCAL_NVP(file_name) &
      GEOCAL_NVP(tile_number_line) & GEOCAL_NVP_(datum) &
      GEOCAL_NVP2("gimbal", gimbal_) & GEOCAL_NVP_(vdef) & GEOCAL_NVP_(tspace) &
      GEOCAL_NVP(old_format);
  // Relative to the archive's directory (ArchivePath).
  file_name_ = ArchivePath(file_name);
  data = std::make_shared<GdalRasterImage>(file_name_.resolved());
  gimbal_->add_observer(*this);
  empty_cache();
}

GEOCAL_SPLIT_IMPLEMENT(AirMspiOrbit);
#endif

AirMspiOrbit::AirMspiOrbit()
{
  // Only called by serialization, do setup that we don't get from xml file.
  blitz::Array<double, 2> empty;
  for(int i = 0; i < 2; ++i)
    data_cache_.push_back(empty);
  next_swap_ = data_cache_.begin();
}

//-----------------------------------------------------------------------
/// Constructor, that takes raw data and create AirMspiNavData from
/// this.
/// Note that I'm not sure about the datum here, the height might be
/// relative to WGS-84 already. I'll check with Mike Bull.
//-----------------------------------------------------------------------

AirMspiNavData::AirMspiNavData(const blitz::Array<double, 1>& Raw_data,
                               const Datum& datum, bool Old_format)
{
  if(Raw_data.rows() < 14) {
    Exception e;
    e << "AirMspiNavData needs 14 raw data values, it was given "
      << Raw_data.rows();
    throw e;
  }
  double u = datum.undulation(Geodetic(Constant::rad_to_deg * Raw_data(1),
                                       Constant::rad_to_deg * Raw_data(2)));
  position = Geodetic(Constant::rad_to_deg * Raw_data(1),
                      Constant::rad_to_deg * Raw_data(2), Raw_data(0) + u);
  velocity[0] = Raw_data(5);
  velocity[1] = Raw_data(4);
  velocity[2] = Raw_data(3);
  ypr[0] = Raw_data(11);
  ypr[1] = Raw_data(6);
  ypr[2] = Raw_data(7);
  ypr_rate[0] = Raw_data(10);
  ypr_rate[1] = Raw_data(8);
  ypr_rate[2] = Raw_data(9);
  gimbal_pos = Raw_data(12);
  gimbal_vel = Raw_data(13);
  if(Old_format) {
    ypr_rate[0] = -Raw_data(10);
    double drift_angle = Raw_data(11);
    double track_made_good_angle = atan2(velocity[0], velocity[1]);
    double true_heading = track_made_good_angle - drift_angle;
    ypr[0] = true_heading;
  }
}

void AirMspiNavData::print(std::ostream& Os) const
{
  Os << "AirMisrNavData:\n"
     << "  Position: " << position << "\n"
     << "  Velocity:  (" << velocity[0] << ", " << velocity[1] << ", "
     << velocity[2] << ") m/s\n"
     << "  Ypr:       (" << ypr[0] << ", " << ypr[1] << ", " << ypr[2]
     << ") radians\n"
     << "  Ypr rate:  (" << ypr_rate[0] << ", " << ypr_rate[1] << ", "
     << ypr_rate[2] << ") radians/s\n"
     << "  Gimbal pos: " << gimbal_pos << " radians\n"
     << "  Gimbal vel: " << gimbal_vel << " radians/sec\n";
}

// This interpolation is used just for reporting data. We actually
// interpolate the final quaternions in the orbit file. But this is
// useful for some of the data dumping tools Mike Bull uses.

AirMspiNavData AirMspiNavData::interpolate(const AirMspiNavData& n1,
                                           const AirMspiNavData& n2, double f)
{
  AirMspiNavData res;
  double lon_interp =
      interpolate_angle(n1.position.longitude() * Constant::deg_to_rad,
                        n2.position.longitude() * Constant::deg_to_rad, f);
  res.position =
      Geodetic(n1.position.latitude() +
                   (n2.position.latitude() - n1.position.latitude()) * f,
               lon_interp * Constant::rad_to_deg,
               n1.position.height_reference_surface() +
                   (n2.position.height_reference_surface() -
                    n1.position.height_reference_surface()) *
                       f);
  for(std::size_t i = 0; i < 3; ++i) {
    res.velocity[i] = n1.velocity[i] + (n2.velocity[i] - n1.velocity[i]) * f;
    res.ypr[i] = interpolate_angle(n1.ypr[i], n2.ypr[i], f);
    res.ypr_rate[i] = n1.ypr_rate[i] + (n2.ypr_rate[i] - n1.ypr_rate[i]) * f;
  }
  res.gimbal_pos = n1.gimbal_pos + (n2.gimbal_pos - n1.gimbal_pos) * f;
  res.gimbal_vel = n1.gimbal_vel + (n2.gimbal_vel - n1.gimbal_vel) * f;
  return res;
}

double AirMspiNavData::interpolate_angle(double v1, double v2, double f)
{
  double v1x = cos(v1);
  double v1y = sin(v1);
  double v2x = cos(v2);
  double v2y = sin(v2);
  double newx = v1x + f * (v2x - v1x);
  double newy = v1y + f * (v2y - v1y);
  return atan2(newy, newx);
}

//-----------------------------------------------------------------------
/// Read the given file.
//-----------------------------------------------------------------------

AirMspiOrbit::AirMspiOrbit(const std::string& Fname,
                           const std::shared_ptr<MspiGimbal>& Gim,
                           const std::shared_ptr<Datum>& D,
                           AircraftOrbitData::VerticalDefinition Def)
  : file_name_(Fname), datum_(D), vdef_(Def), gimbal_(Gim)
{
  data = std::make_shared<GdalRasterImage>(file_name_.resolved());
  Time epoch = Time::parse_time(data->metadata<std::string>("epoch"));
  min_tm = epoch + data->metadata<double>("first_time");
  max_tm = epoch + data->metadata<double>("last_time");
  tspace_ = data->metadata<double>("interval");
  old_format = (data_version() == "v0");
  // Right now, just hardcode the number of lines to keep in a tile.
  // We can revisit this if needed.
  blitz::Array<double, 2> empty;
  for(int i = 0; i < 2; ++i)
    data_cache_.push_back(empty);
  next_swap_ = data_cache_.begin();
  tile_number_line = 10000;
  gimbal_->add_observer(*this);
  empty_cache();
}

//-----------------------------------------------------------------------
/// Empty out the cache, and initialize to the right size.
//-----------------------------------------------------------------------

void AirMspiOrbit::empty_cache()
{
  std::vector<std::shared_ptr<QuaternionOrbitData>> new_cache(
      static_cast<std::size_t>(data->number_line()));
  cache_.swap(new_cache);
}

//-----------------------------------------------------------------------
/// Get the raw data, updating our cache if needed. Called with
/// data_mutex held.
//-----------------------------------------------------------------------

blitz::Array<double, 1> AirMspiOrbit::raw_data(int Index) const
{
  for(const auto& i : data_cache_)
    if(i.lbound(0) <= Index && Index <= i.ubound(0))
      return i(Index, blitz::Range::all());
  int lstart = (Index / tile_number_line) * tile_number_line;
  int lend = std::min(lstart + tile_number_line, data->number_line());
  (*next_swap_)
      .reference(
          data->read_double(lstart, 0, lend - lstart, data->number_sample()));
  (*next_swap_).reindexSelf(blitz::shape(lstart, 0));
  blitz::Array<double, 1> res = (*next_swap_)(Index, blitz::Range::all());
  ++next_swap_;
  if(next_swap_ == data_cache_.end())
    next_swap_ = data_cache_.begin();
  return res;
}

//-----------------------------------------------------------------------
/// Navigation data for the given index.
//-----------------------------------------------------------------------

AirMspiNavData AirMspiOrbit::nav_data(int Index) const
{
  range_check(Index, 0, data->number_line());
  std::scoped_lock lck(data_mutex);
  return AirMspiNavData(raw_data(Index), *datum_, old_format);
}

//-----------------------------------------------------------------------
/// Nav data at the given time. Note that we interpolate the nav data,
/// in a way *different* than we do for the actual orbit_data. This is
/// meant for use in various reporting tools Mike Bull uses, not for
/// actually calculating the orbit data with.
//-----------------------------------------------------------------------

AirMspiNavData AirMspiOrbit::nav_data(const Time& T) const
{
  range_check(T, min_time(), max_time());
  double x = (T - min_time()) / time_spacing();
  int i = static_cast<int>(floor(x));
  double f = x - i;
  return AirMspiNavData::interpolate(nav_data(i), nav_data(i + 1), f);
}

//-----------------------------------------------------------------------
/// Orbit data for given index.
//-----------------------------------------------------------------------

std::shared_ptr<QuaternionOrbitData>
AirMspiOrbit::orbit_data_index_with_derivative(int Index) const
{
  range_check(Index, 0, data->number_line());
  AirMspiNavData n1 = nav_data(Index);
  // The velocity is the difference with the next row, or for the last
  // row with the one before (bug hunt finding 132: the last interval
  // of the orbit needs the last row's orbit data).
  int index2 = neighbour_index(Index);
  AirMspiNavData n2 = nav_data(index2);
  // This goes from station to spacecraft
  boost::math::quaternion<AutoDerivative<double>> station_to_sc =
      gimbal_->station_to_sc_with_derivative(n1.gimbal_pos);
  // This goes from spacecraft to cf
  AircraftOrbitData od(min_time() + Index * time_spacing(), n1.position,
                       min_time() + index2 * time_spacing(), n2.position,
                       n1.ypr[2] * Constant::rad_to_deg,
                       n1.ypr[1] * Constant::rad_to_deg,
                       n1.ypr[0] * Constant::rad_to_deg, vdef_);
  // Tack these 2 transforms together
  return std::make_shared<QuaternionOrbitData>(
      od.time_with_derivative(), od.position_cf(),
      od.position_cf_with_derivative(), od.velocity_cf_with_derivative(),
      od.sc_to_cf_with_derivative() * station_to_sc);
}

std::shared_ptr<QuaternionOrbitData>
AirMspiOrbit::orbit_data_index(int Index) const
{
  range_check(Index, 0, data->number_line());
  const auto ind = static_cast<std::size_t>(Index);
  {
    std::scoped_lock lck(data_mutex);
    if(cache_[ind])
      return cache_[ind];
  }
  // Made without the lock (nav_data takes it). Two threads may both make
  // one; the first one stored is kept.
  AirMspiNavData n1 = nav_data(Index);
  // The velocity is the difference with the next row, or for the last
  // row with the one before (bug hunt finding 132: the last interval
  // of the orbit needs the last row's orbit data).
  int index2 = neighbour_index(Index);
  AirMspiNavData n2 = nav_data(index2);
  // This goes from station to spacecraft
  boost::math::quaternion<double> station_to_sc =
      gimbal_->station_to_sc(n1.gimbal_pos);
  // This goes from spacecraft to cf
  AircraftOrbitData od(min_time() + Index * time_spacing(), n1.position,
                       min_time() + index2 * time_spacing(), n2.position,
                       n1.ypr[2] * Constant::rad_to_deg,
                       n1.ypr[1] * Constant::rad_to_deg,
                       n1.ypr[0] * Constant::rad_to_deg, vdef_);
  // Tack these 2 transforms together
  auto q = std::make_shared<QuaternionOrbitData>(od.time(), od.position_cf(),
                                                 od.velocity_cf(),
                                                 od.sc_to_cf() * station_to_sc);
  std::scoped_lock lck(data_mutex);
  if(!cache_[ind])
    cache_[ind] = std::move(q);
  return cache_[ind];
}

std::shared_ptr<OrbitData> AirMspiOrbit::orbit_data(Time T) const
{
  range_check(T, min_time(), max_time());
  int i = static_cast<int>(floor((T - min_time()) / time_spacing()));
  std::shared_ptr<QuaternionOrbitData> q1 = orbit_data_index(i);
  std::shared_ptr<QuaternionOrbitData> q2 = orbit_data_index(i + 1);
  return QuaternionOrbitData::interpolate(*q1, *q2, T);
}

std::shared_ptr<OrbitData>
AirMspiOrbit::orbit_data(const TimeWithDerivative& T) const
{
  range_check(T.value(), min_time(), max_time());
  int i = static_cast<int>(floor((T.value() - min_time()) / time_spacing()));
  std::shared_ptr<QuaternionOrbitData> q1 = orbit_data_index_with_derivative(i);
  std::shared_ptr<QuaternionOrbitData> q2 =
      orbit_data_index_with_derivative(i + 1);
  return QuaternionOrbitData::interpolate(*q1, *q2, T);
}

std::shared_ptr<CartesianFixed> AirMspiOrbit::position_cf(Time T) const
{
  range_check(T, min_time(), max_time());
  int i = static_cast<int>(floor((T - min_time()) / time_spacing()));
  double t = (T - min_time()) - i * time_spacing();
  std::array<double, 3> p1 = nav_data(i).position.convert_to_cf()->position;
  std::array<double, 3> p2 = nav_data(i + 1).position.convert_to_cf()->position;
  std::array<double, 3> vel1{}, vel2{};
  for(std::size_t k = 0; k < 3; ++k)
    vel1[k] = (p2[k] - p1[k]) / time_spacing();
  // The velocity at row i + 1 is the forward difference, as at row i,
  // except in the last interval, where there is no row i + 2 (bug hunt
  // finding 132) and the backward difference is used.
  if(i + 2 < data->number_line()) {
    std::array<double, 3> p3 =
        nav_data(i + 2).position.convert_to_cf()->position;
    for(std::size_t k = 0; k < 3; ++k)
      vel2[k] = (p3[k] - p2[k]) / time_spacing();
  } else
    vel2 = vel1;
  std::array<double, 3> pres{}, vres{};
  interpolate(p1, vel1, p2, vel2, t, time_spacing(), pres, vres);
  return std::shared_ptr<CartesianFixed>(new Ecr(pres));
}

void AirMspiOrbit::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "AirMspiOrbit:\n"
     << "  File name:    " << file_name() << "\n"
     << "  Data version: " << data_version() << "\n"
     << "  Min time:     " << min_time() << "\n"
     << "  Max time:     " << max_time() << "\n"
     << "  Time spacing: " << time_spacing() << "\n"
     << "  Flight description:\n";
  opad << flight_description() << "\n";
  opad.strict_sync();
  Os << "  Gimbal:\n";
  opad << *gimbal_ << "\n";
  opad.strict_sync();
}
