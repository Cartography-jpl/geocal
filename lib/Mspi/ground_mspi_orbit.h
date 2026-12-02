#ifndef GROUND_MSPI_ORBIT_H
#define GROUND_MSPI_ORBIT_H
#include "orbit.h"		// Definition of Orbit

namespace GeoCal {
/****************************************************************//**
  This models the MSPI ground orbit. We don't actually move, of
  course, but the zenith angle does change over time.

  The angles (MSPI's own convention, geocal 2.0 finding 137): the
  zenith angle at time T is Start_elevation_angle + (T - Start_time) *
  Rotation_rate. Despite the name (kept for the python keyword, the
  property and saved objects), Start_elevation_angle is a *zenith*
  angle: 0 points the spacecraft +z axis straight up, and 30 points
  it 30 degrees from up (elevation 60).

  The instrument rotates about its y axis, which is horizontal at
  azimuth Azimuth - 90. A positive zenith angle tilts +z *away* from
  Azimuth: +z points to azimuth Azimuth + 180 (Azimuth 45 with
  zenith 30 looks toward azimuth 225, i.e. -135), a negative zenith
  angle toward Azimuth. The +x axis is in the same vertical plane, at
  azimuth Azimuth, the zenith angle above the horizon. Azimuths are
  clockwise from north (east is 90).
*******************************************************************/

class GroundMspiOrbit : public Orbit {
public:
//-----------------------------------------------------------------------
/// Constructor. The angles should be in degrees, and the rate is in
/// degrees per second. Start_elevation_angle is the starting zenith
/// angle, see the class comment for the convention.
//-----------------------------------------------------------------------

  GroundMspiOrbit(const Time& Start_time,
		  boost::shared_ptr<GroundCoordinate>& Pos,
		  double Azimuth,
		  double Start_elevation_angle,
		  double Rotation_rate)
    : tstart(Start_time),
      pos(Pos),
      azimuth_(Azimuth),
      start_elevation_angle_(Start_elevation_angle),
      rotation_rate_(Rotation_rate)
  { }

//-----------------------------------------------------------------------
/// Destructor.
//-----------------------------------------------------------------------

  virtual ~GroundMspiOrbit() {}

//-----------------------------------------------------------------------
/// Starting time
//-----------------------------------------------------------------------

  Time start_time() const { return tstart; }

//-----------------------------------------------------------------------
/// Position
//-----------------------------------------------------------------------

  const boost::shared_ptr<GroundCoordinate>& position() const {return pos;}

//-----------------------------------------------------------------------
/// Azimuth angle, in degrees: the azimuth of the +x axis, +z
/// points to the opposite azimuth for a positive zenith angle (see
/// the class comment).
//-----------------------------------------------------------------------

  double azimuth() const {return azimuth_;}

//-----------------------------------------------------------------------
/// Starting zenith angle, in degrees (the name is historical: it is
/// not an elevation angle, see the class comment).
//-----------------------------------------------------------------------

  double start_elevation_angle() const {return start_elevation_angle_;}

//-----------------------------------------------------------------------
/// Rotation rate of the zenith angle, in deg/sec
//-----------------------------------------------------------------------

  double rotation_rate() const {return rotation_rate_; }

  virtual boost::shared_ptr<OrbitData> orbit_data(Time T) const;
  virtual boost::shared_ptr<OrbitData> 
  orbit_data(const TimeWithDerivative& T) const;
  virtual void print(std::ostream& Os) const;
private:
  Time tstart;
  boost::shared_ptr<GroundCoordinate> pos;
  double azimuth_, start_elevation_angle_, rotation_rate_;
  GroundMspiOrbit() {}
  friend class boost::serialization::access;
  template<class Archive>
  void serialize(Archive & ar, const unsigned int version);
};
}

GEOCAL_EXPORT_KEY(GroundMspiOrbit);
#endif

