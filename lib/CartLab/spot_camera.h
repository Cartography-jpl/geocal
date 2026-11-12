#ifndef SPOT_CAMERA_H
#define SPOT_CAMERA_H
#include "camera.h"
#include <vector>

namespace GeoCal {
/****************************************************************/ /**
  This class models the SPOT camera. The camera parameters are given
  by an DIMAP file. This file is an XML file format. You can find 
  documentation for this format at
  http://www.spot.com/web/SICORP/452-sicorp-the-dimap-format.php.

  We don't actually read this file format. XML is a bit of a pain to
  deal with in C++, and is much easier to process in Ruby. So we set
  up an interface that just takes the PSI_X and PSI_Y values for each
  pixel. The Afids class Dimap processes the XML file and can use that
  to create an instance of this class.

  The various angles and so forth are described in the "SPOT Geometry
  Handbook", available at
  http://www.spotimage.com/automne_modules_files/standard/public/p229_0b9c0d94a22e77aac09df2b360c73073SPOT_Geometry_Handbook.pdf
*******************************************************************/

class SpotCamera : public Camera {
public:
  SpotCamera(const std::vector<double>& Psi_x,
             const std::vector<double>& Psi_y);
  ~SpotCamera() override = default;

  //-----------------------------------------------------------------------
  /// Number of bands in camera.
  //-----------------------------------------------------------------------

  int number_band() const override { return 1; }

  //-----------------------------------------------------------------------
  /// Number of lines in camera for given band.
  //-----------------------------------------------------------------------

  int number_line([[maybe_unused]] int Band) const override { return 1; }

  //-----------------------------------------------------------------------
  /// Number of samples in camera for given band.
  //-----------------------------------------------------------------------

  int number_sample([[maybe_unused]] int Band) const override
  {
    return static_cast<int>(psi_x_.size());
  }

  FrameCoordinate frame_coordinate(const ScLookVector& Sl,
                                   int Band) const override;
  FrameCoordinateWithDerivative
  frame_coordinate_with_derivative(const ScLookVectorWithDerivative& Sl,
                                   int Band) const override;
  ScLookVector sc_look_vector(const FrameCoordinate& F,
                              int Band) const override;
  ScLookVectorWithDerivative
  sc_look_vector_with_derivative(const FrameCoordinateWithDerivative& F,
                                 int Band) const override;
  void print(std::ostream& Os) const override;
  const std::vector<double> psi_x() const { return psi_x_; }
  const std::vector<double> psi_y() const { return psi_y_; }
protected:
  SpotCamera() = default;
private:
  std::vector<double> psi_x_;
  std::vector<double> psi_y_;
  GEOCAL_SERIALIZABLE();
};
}
GEOCAL_EXPORT_KEY(SpotCamera);
#endif
