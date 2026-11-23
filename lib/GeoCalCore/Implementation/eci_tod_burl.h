#pragma once
#include "eci.h"

namespace GeoCal {

/****************************************************************/ /**
  This is a ECI true of date coordinate. This is a dynamic frame that
  uses the true equator and equinox of a particular data.

  This implementation uses Mike Burl's code. I believe EciTod is 
  more accurate since it accounts for polar drift, but I'm not
  positive. We want to be able to compare between the two, so I'll
  put this in place.
*******************************************************************/

class EciTodBurl : public CartesianInertial {
public:
  enum { EARTH_NAIF_CODE = 399 };

  //-----------------------------------------------------------------------
  /// Default constructor, doesn't initialize position.
  //-----------------------------------------------------------------------

  EciTodBurl() = default;

  //-----------------------------------------------------------------------
  /// Make an EciTod with the given position, in meters.
  //-----------------------------------------------------------------------

  EciTodBurl(double X, double Y, double Z)
  {
    position[0] = X;
    position[1] = Y;
    position[2] = Z;
  }

  //-----------------------------------------------------------------------
  /// Create an Eci with the given position in meters.
  //-----------------------------------------------------------------------

  explicit EciTodBurl(const std::array<double, 3>& Pos) { position = Pos; }
  std::shared_ptr<CartesianFixed> convert_to_cf(const Time& T) const override;
  Matrix<double, 3> ci_to_cf(const Time& T) const override;
  Matrix<double, 6> ci_to_cf_with_vel(const Time& T) const override;

  //-----------------------------------------------------------------------
  /// Create an instance of whatever type of CartesianInertial this is.
  //-----------------------------------------------------------------------

  std::shared_ptr<CartesianInertial>
  create(std::array<double, 3> P) const override
  {
    return std::shared_ptr<CartesianInertial>(new EciTodBurl(P));
  }

  std::shared_ptr<CartesianInertial> reference_surface_intersect_approximate(
      const CartesianInertialLookVector& Cl,
      double Height_reference_surface = 0) const override;

  //-----------------------------------------------------------------------
  /// Print to given stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// delta_ut1 to use in time conversion.
  /// A process wide setting: set it before starting threads that use
  /// geocal, not while they run (nothing locks it).
  //-----------------------------------------------------------------------

  static double delta_ut1;

  int naif_code() const override { return EARTH_NAIF_CODE; }
private:
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(EciTodBurl);
