#pragma once
#include "orbit.h"
#include "archive_path.h"
#include "ecr.h"

namespace GeoCal {
/****************************************************************/ /**
  This is an orbit that uses a SPICE kernel as the underlying 
  implementation.

  This class is used with earth satellites. Compare this class with
  SpicePlanetOrbit. These could perhaps be merged at some point, but
  for right now just keep these separate. Don't have enough experience
  with these classes yet to know what the interface should be like, or
  if these really could be merged.
*******************************************************************/
class SpiceOrbit : public Orbit {
public:
  enum { ISS_ID = 25544 };
  explicit SpiceOrbit(int Satellite_id, const std::string& Kernel_name = "",
                      int Body_id = Ecr::EARTH_NAIF_CODE);
  std::shared_ptr<OrbitData> orbit_data(Time T) const override;
  std::shared_ptr<OrbitData>
  orbit_data(const TimeWithDerivative& T) const override
  {
    // The time derivative of the position from the velocity (we
    // have no derivatives of our own)
    return orbit_data_time_derivative_from_velocity(T);
  }
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// The satellite ID. This is used to generate the number that the
  /// SPICE toolkit uses, for example the TLE spacecraft code. Note that
  /// the SPICE number is actually -100000 - satellite ID
  //-----------------------------------------------------------------------

  int satellite_id() const { return satellite_id_; }
protected:
  SpiceOrbit() = default;
private:
  int body_id_{};
  int satellite_id_{};
  int satellite_spice_id() const { return -100000 - satellite_id_; }
  ArchivePath kernel_name_;
  GEOCAL_SERIALIZABLE_SPLIT();
};
}

GEOCAL_EXPORT_KEY(SpiceOrbit);
