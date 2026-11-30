#include "argus_camera.h"
#include "gdal_raster_image.h"
#include "geocal_serialize_support.h"
#include <sstream>
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void ArgusCamera::serialize(Archive& ar,
                            [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(QuaternionCamera);
  ar& GEOCAL_NVP_(roll) & GEOCAL_NVP_(pitch) & GEOCAL_NVP_(yaw);
  // Archives from before 2.0 have an empty parameter mask; give them the
  // QuaternionCamera one, all fitted (as a new camera has).
  if(Archive::is_loading::value &&
     parameter_mask_.rows() < 6 + 2 * number_band()) {
    parameter_mask_.resize(6 + 2 * number_band());
    parameter_mask_ = true;
  }
}

GEOCAL_IMPLEMENT(ArgusCamera);
#endif

//-----------------------------------------------------------------------
/// Create a ARGUS camera. We read one of the image jpeg files to get
/// camera metadata used to describe the camera. Yaw, Pitch and Roll
/// are in degrees, Focal_length is in mm.
//-----------------------------------------------------------------------

ArgusCamera::ArgusCamera(double Yaw, double Pitch, double Roll,
                         double Focal_length)
  : roll_(Roll), pitch_(Pitch), yaw_(Yaw)
{
  focal_length_ = Focal_length;
  nband_ = 1;
  nline_ = 3744;
  nsamp_ = 5616;
  frame_convention_ = QuaternionCamera::LINE_IS_X;
  principal_point_.emplace_back(FrameCoordinate(nline_ / 2.0, nsamp_ / 2.0));
  line_direction_ = QuaternionCamera::INCREASE_IS_NEGATIVE;
  sample_direction_ = QuaternionCamera::INCREASE_IS_POSITIVE;

  // For now, hardwire this to fit a sensor size of 36.0 x 24.0 mm.
  // This is the actual image sensor size according to canon, and may
  // be more accurate than what we are reading from the jpeg. We'll
  // want to examine this more carefully.

  line_pitch_ = 24.0 / number_line(0);
  sample_pitch_ = 36.0 / number_sample(0);
  // Same parameters as QuaternionCamera, all fitted by default
  parameter_mask_.resize(6 + 2 * number_band());
  parameter_mask_ = true;

  frame_to_sc(quat_rot("ZYX", Yaw * Constant::deg_to_rad,
                       Pitch * Constant::deg_to_rad,
                       Roll * Constant::deg_to_rad));
}

//-----------------------------------------------------------------------
/// This converts from ScLookVector to FrameCoordinate for a given
/// band. Note that the FrameCoordinate may be outside of the range
/// (0, number_line(band) - 1), (0, number_sample(band) - 1), this
/// just means the look vector is not with the active portion of the
/// camera (i.e., it is not seen).
//-----------------------------------------------------------------------

FrameCoordinate ArgusCamera::frame_coordinate(const ScLookVector& Sl,
                                              int Band) const
{
  range_check(Band, 0, 1);

  // Just reverse of sc_look_vector.
  boost::math::quaternion<double> fv =
      conj(frame_to_sc()) * Sl.look_quaternion() * frame_to_sc();
  FrameCoordinate fc;
  // The principal point, as QuaternionCamera::sc_look_vector uses it (it
  // is a fitted parameter; this used the image centre, its default)
  fc.line =
      principal_point(0).line -
      focal_length() * (fv.R_component_2() / fv.R_component_4()) / line_pitch();
  fc.sample = principal_point(0).sample +
              focal_length() * (fv.R_component_3() / fv.R_component_4()) /
                  sample_pitch();
  return fc;
}

//-----------------------------------------------------------------------
/// Print to a stream.
//-----------------------------------------------------------------------

void ArgusCamera::print(std::ostream& Os) const
{
  Os << "ArgusCamera:\n"
     << "   Number line:     " << number_line(0) << "\n"
     << "   Number sample:   " << number_sample(0) << "\n"
     << "   Focal length:    " << focal_length() << " mm\n"
     << "   Line pitch:      " << line_pitch() << " mm\n"
     << "   Sample pitch:    " << sample_pitch() << " mm\n"
     << "   Yaw:             " << yaw() << " deg\n"
     << "   Pitch:           " << pitch() << " deg\n"
     << "   Roll:            " << roll() << " deg\n";
}
