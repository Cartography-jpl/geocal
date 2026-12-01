#include "ground_mspi_orbit.h"
#include "constant.h"
#include "geocal_serialize_support.h"
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void GroundMspiOrbit::serialize(Archive& ar,
                                [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(Orbit) & GEOCAL_NVP(tstart) & GEOCAL_NVP(pos) &
      GEOCAL_NVP_(azimuth) & GEOCAL_NVP_(start_elevation_angle) &
      GEOCAL_NVP_(rotation_rate);
}

GEOCAL_IMPLEMENT(GroundMspiOrbit);
#endif

//-----------------------------------------------------------------------
/// Orbit data at time T. The zenith angle is
/// start_elevation_angle() + (T - start_time()) * rotation_rate() (a
/// zenith angle despite the name, see the class comment).
//-----------------------------------------------------------------------

std::shared_ptr<OrbitData> GroundMspiOrbit::orbit_data(Time T) const
{
  // Space craft to local north
  double zenith = (start_elevation_angle_ + (T - tstart) * rotation_rate_);
  boost::math::quaternion<double> sc_to_ln =
      quat_rot("zy", (90 - azimuth_) * Constant::deg_to_rad,
               -zenith * Constant::deg_to_rad);
  boost::math::quaternion<double> ln_to_cf = LnLookVector::enu_to_cf(*pos);
  boost::math::quaternion<double> sc_to_cf = ln_to_cf * sc_to_ln;
  std::array<double, 3> vel = {{0, 0, 0}};
  return std::shared_ptr<OrbitData>(
      new QuaternionOrbitData(T, pos->convert_to_cf(), vel, sc_to_cf));
}

std::shared_ptr<OrbitData>
GroundMspiOrbit::orbit_data(const TimeWithDerivative& T) const
{
  // Space craft to local north
  AutoDerivative<double> zenith =
      (start_elevation_angle_ + (T - tstart) * rotation_rate_);
  boost::math::quaternion<AutoDerivative<double>> sc_to_ln = quat_rot(
      "zy", AutoDerivative<double>((90 - azimuth_) * Constant::deg_to_rad),
      -zenith * Constant::deg_to_rad);
  boost::math::quaternion<double> ln_to_cf = LnLookVector::enu_to_cf(*pos);
  boost::math::quaternion<AutoDerivative<double>> sc_to_cf =
      ln_to_cf * sc_to_ln;
  std::array<AutoDerivative<double>, 3> vel = {{AutoDerivative<double>(0),
                                                AutoDerivative<double>(0),
                                                AutoDerivative<double>(0)}};
  std::shared_ptr<CartesianFixed> p = pos->convert_to_cf();
  std::array<AutoDerivative<double>, 3> pos_der = {
      {AutoDerivative<double>(p->position[0]),
       AutoDerivative<double>(p->position[1]),
       AutoDerivative<double>(p->position[2])}};
  return std::shared_ptr<OrbitData>(
      new QuaternionOrbitData(T, p, pos_der, vel, sc_to_cf));
}

void GroundMspiOrbit::print(std::ostream& Os) const
{
  Os << "GroundMspiOrbit\n"
     << "  Start time: " << tstart << "\n"
     << "  Position:   " << *pos << "\n"
     << "  Azimuth:    " << azimuth_ << " deg\n"
     << "  Start zenith angle:    " << start_elevation_angle_ << " deg\n"
     << "  Rotation rate:         " << rotation_rate_ << " deg/s\n";
}
