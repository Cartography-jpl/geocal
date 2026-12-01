#pragma once
#include "ipi_image_ground_connection.h"
// Definition of IpiImageGroundConnection
#include "quaternion_camera.h" // Definition of QuaternionCamera.

namespace GeoCal {

/****************************************************************/ /**
  This is an ImageGroundConnection for GroundMspi.

  GroundMspi was a ground based instrument used for lab measurements,
  not an imaging instrument in orbit. An ImageGroundConnection doesn't
  really fit it, but putting it in this framework lets the rest of
  GeoCal work with its data. The code is kept working because old data
  sometimes gets new analysis.

  Start_elevation_angle is a zenith angle, see GroundMspiOrbit for
  the convention.

  Known limitation (accepted): image_coordinate, which goes through
  Ipi, only inverts the look vector to about 2 samples (the line is
  within about 0.01). ground_coordinate and cf_look_vector are not
  affected.
*******************************************************************/

class GroundMspiIgc : public virtual IpiImageGroundConnection {
public:
  GroundMspiIgc(const Time& Start_time, std::shared_ptr<GroundCoordinate>& Pos,
                double Azimuth, double Start_elevation_angle,
                double Rotation_rate, const std::vector<Time>& Time_tag,
                const std::string& Camera_config, int Band);
  GroundMspiIgc(const Time& Start_time, std::shared_ptr<GroundCoordinate>& Pos,
                double Azimuth, double Start_elevation_angle,
                double Rotation_rate, const std::vector<Time>& Time_tag,
                const std::shared_ptr<QuaternionCamera>& Cam, int Band);
  DcsLookVector solar_look(int Line_number) const;
  DcsLookVector normal_look(int Line_number) const;
  DcsLookVector pixel_look(int Sample_number) const;

  //-----------------------------------------------------------------------
  /// Band that we are using.
  //-----------------------------------------------------------------------

  int band() const { return ipi()->band(); }

  //-----------------------------------------------------------------------
  /// Set band that we are using.
  //-----------------------------------------------------------------------

  void band(int B) { ipi()->band(B); }


private:
  // This is a duplicate of what is passed to the base class. We have
  // a copy here because some things we do with this class requires a
  // QuaternionCamera (which can convert to and from DcsLookVector,
  // that a general camera can't.
  std::shared_ptr<QuaternionCamera> mspi_cam;

  GroundMspiIgc() = default;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(GroundMspiIgc);
