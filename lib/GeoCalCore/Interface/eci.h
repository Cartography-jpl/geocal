#pragma once
#include "ground_coordinate.h"
#include "ecr.h"

namespace GeoCal {

/****************************************************************/ /**
  This is a ECI coordinate (J2000)

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class Eci : public CartesianInertial {
public:
  GEOCAL_THREAD_SAFE(Eci)
  enum { EARTH_NAIF_CODE = 399 };

  //-----------------------------------------------------------------------
  /// Default constructor, doesn't initialize position.
  //-----------------------------------------------------------------------

  Eci() = default;

  //-----------------------------------------------------------------------
  /// Convert from Ecr to Eci
  //-----------------------------------------------------------------------

  Eci(const Ecr& P, const Time& T)
  {
    CartesianFixed::toolkit_coordinate_interface->to_inertial(
        static_cast<int>(EARTH_NAIF_CODE), T, P, *this);
  }

  //-----------------------------------------------------------------------
  /// Convert from GroundCoordinate to Eci
  //-----------------------------------------------------------------------

  Eci(const GroundCoordinate& Gc, const Time& T)
  {
    Ecr p(Gc);
    CartesianFixed::toolkit_coordinate_interface->to_inertial(
        static_cast<int>(EARTH_NAIF_CODE), T, p, *this);
  }

  //-----------------------------------------------------------------------
  /// Make an Eci with the given position, in meters.
  //-----------------------------------------------------------------------

  Eci(double X, double Y, double Z)
  {
    position[0] = X;
    position[1] = Y;
    position[2] = Z;
  }

  //-----------------------------------------------------------------------
  /// Create an Eci with the given position in meters.
  //-----------------------------------------------------------------------

  explicit Eci(const std::array<double, 3>& Pos) { position = Pos; }
  std::shared_ptr<CartesianFixed> convert_to_cf(const Time& T) const override;

  //-----------------------------------------------------------------------
  /// Matrix to convert Eci to Ecr. The transpose of this will convert
  /// Ecr to Eci.
  //-----------------------------------------------------------------------

  Matrix<double, 3> ci_to_cf(const Time& T) const override
  {
    return CartesianFixed::toolkit_coordinate_interface->to_fixed(
        EARTH_NAIF_CODE, T);
  }

  //-----------------------------------------------------------------------
  /// Matrix to convert Eci to Ecr with velocity. The transpose of this
  /// will convert Ecr to Eci.
  //-----------------------------------------------------------------------

  Matrix<double, 6> ci_to_cf_with_vel(const Time& T) const override
  {
    return CartesianFixed::toolkit_coordinate_interface->to_fixed_with_vel(
        EARTH_NAIF_CODE, T);
  }

  //-----------------------------------------------------------------------
  /// Create an instance of whatever type of CartesianInertial this is.
  //-----------------------------------------------------------------------

  std::shared_ptr<CartesianInertial>
  create(std::array<double, 3> P) const override
  {
    return std::shared_ptr<CartesianInertial>(new Eci(P));
  }

  std::shared_ptr<CartesianInertial> reference_surface_intersect_approximate(
      const CartesianInertialLookVector& Cl,
      double Height_reference_surface = 0) const override;

  int naif_code() const override { return EARTH_NAIF_CODE; }

  //-----------------------------------------------------------------------
  /// Print to given stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override;
private:
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(Eci);
