#pragma once
#include "orbit.h" // Definition of Orbit
#include <utility>

namespace GeoCal {
/****************************************************************/ /**
  This models the MSPI ground orbit. We don't actually move, of
  course, but the zenith angle does change over time.
*******************************************************************/

class GroundMspiOrbit : public Orbit {
public:
  //-----------------------------------------------------------------------
  /// Constructor. The angles should be in degrees, and the rate is in
  /// degrees per second.
  //-----------------------------------------------------------------------

  GroundMspiOrbit(Time Start_time, std::shared_ptr<GroundCoordinate>& Pos,
                  double Azimuth, double Start_elevation_angle,
                  double Rotation_rate)
    : tstart(std::move(Start_time)), pos(Pos), azimuth_(Azimuth),
      start_elevation_angle_(Start_elevation_angle),
      rotation_rate_(Rotation_rate)
  {
  }

  //-----------------------------------------------------------------------
  /// Starting time
  //-----------------------------------------------------------------------

  Time start_time() const { return tstart; }

  //-----------------------------------------------------------------------
  /// Position
  //-----------------------------------------------------------------------

  const std::shared_ptr<GroundCoordinate>& position() const { return pos; }

  //-----------------------------------------------------------------------
  /// Azimuth angle, in degrees
  //-----------------------------------------------------------------------

  double azimuth() const { return azimuth_; }

  //-----------------------------------------------------------------------
  /// Starting elevation angle, in degrees.
  //-----------------------------------------------------------------------

  double start_elevation_angle() const { return start_elevation_angle_; }

  //-----------------------------------------------------------------------
  /// Rotation rate of elevation angle, in deg/sec
  //-----------------------------------------------------------------------

  double rotation_rate() const { return rotation_rate_; }

  std::shared_ptr<OrbitData> orbit_data(Time T) const override;
  std::shared_ptr<OrbitData>
  orbit_data(const TimeWithDerivative& T) const override;
  void print(std::ostream& Os) const override;
private:
  Time tstart;
  std::shared_ptr<GroundCoordinate> pos;
  double azimuth_{}, start_elevation_angle_{}, rotation_rate_{};
  GroundMspiOrbit() = default;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(GroundMspiOrbit);
