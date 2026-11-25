#pragma once
#include "printable.h"
#include "auto_derivative.h"

namespace GeoCal {

/****************************************************************/ /**
  This is the coordinates of a frame camera.

  We use the same convention that we do for ImageCoordinate, the
  center of a pixel in the frame camera is at an integer value. So the 
  first pixel goes from frame coordinate (-0.5, -0.5) to (0.5, 0.5).
*******************************************************************/

class FrameCoordinate : public Printable<FrameCoordinate> {
public:
  GEOCAL_THREAD_SAFE(FrameCoordinate)
  //-----------------------------------------------------------------------
  /// Default constructor.
  //-----------------------------------------------------------------------

  FrameCoordinate() = default;

  //-----------------------------------------------------------------------
  /// Create a FrameCoordinate with the given coordinates.
  //-----------------------------------------------------------------------

  FrameCoordinate(double L, double S) : line(L), sample(S) {}
  double line{};   ///< Line number
  double sample{}; ///< Sample number
  void print(std::ostream& Os) const;
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is the coordinates of a frame camera, including derivatives.
*******************************************************************/

class FrameCoordinateWithDerivative
  : public Printable<FrameCoordinateWithDerivative> {
public:
  GEOCAL_THREAD_SAFE(FrameCoordinateWithDerivative)
  //-----------------------------------------------------------------------
  /// Default constructor.
  //-----------------------------------------------------------------------

  FrameCoordinateWithDerivative() = default;

  //-----------------------------------------------------------------------
  /// Create FrameCoordinateWithDerivative from FrameCoordinate, so line
  /// and sample are constants rather than having a gradient.
  //-----------------------------------------------------------------------
  // NOLINTNEXTLINE(google-explicit-constructor): a FrameCoordinate converts to a constant FrameCoordinateWithDerivative
  FrameCoordinateWithDerivative(const FrameCoordinate& F)
  {
    line = F.line;
    sample = F.sample;
  }

  //-----------------------------------------------------------------------
  /// Create a FrameCoordinateWithDerivative with the given coordinates.
  //-----------------------------------------------------------------------

  FrameCoordinateWithDerivative(const AutoDerivative<double>& L,
                                const AutoDerivative<double>& S)
    : line(L), sample(S)
  {
  }
  AutoDerivative<double> line;   ///< Line number
  AutoDerivative<double> sample; ///< Sample number
  void print(std::ostream& Os) const;

  //-----------------------------------------------------------------------
  /// Strip off derivative information and return FrameCoordinate.
  //-----------------------------------------------------------------------
  FrameCoordinate value() const
  {
    return FrameCoordinate(line.value(), sample.value());
  }
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(FrameCoordinate);
GEOCAL_EXPORT_KEY(FrameCoordinateWithDerivative);
