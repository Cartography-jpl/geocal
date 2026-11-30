#pragma once
#include "orbit.h"

namespace GeoCal {
/****************************************************************/ /**
  This wraps around the JPL SPICE kepler orbit calculation data,
  making it into a geocal Orbit.
*******************************************************************/
class SpiceKeplerOrbit : public Orbit {
public:
  explicit SpiceKeplerOrbit(const blitz::Array<double, 1>& elements,
                            Time min_time = Time::min_valid_time,
                            Time max_time = Time::max_valid_time);
  std::shared_ptr<OrbitData> orbit_data(Time T) const override;
  std::shared_ptr<OrbitData>
  orbit_data(const TimeWithDerivative& T) const override
  {
    // The time derivative of the position from the velocity (we
    // have no derivatives of our own)
    return orbit_data_time_derivative_from_velocity(T);
  }
  const blitz::Array<double, 1>& elements() const { return elements_; }
  void print(std::ostream& Os) const override;
  static double mu(const std::string& Body_name);
  static blitz::Array<double, 1>
  spice_conics(const blitz::Array<double, 1>& elements, const Time& T);
  static blitz::Array<double, 1> spice_oscelt(const OrbitData& Od);
private:
  SpiceKeplerOrbit() = default;
  blitz::Array<double, 1> elements_;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(SpiceKeplerOrbit);
