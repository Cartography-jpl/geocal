#pragma once
#include "ground_coordinate.h"

namespace GeoCal {
class Geodetic; // Forward declaration

/****************************************************************/ /**
  This is a ground coordinate, represented in ECR coordinates.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class Ecr : public CartesianFixed {
public:
  GEOCAL_THREAD_SAFE(Ecr)
  enum { EARTH_NAIF_CODE = 399, MOON_NAIF_CODE = 301, SUN_NAIF_CODE = 10 };

  explicit Ecr(const GroundCoordinate& Gc);

  //-----------------------------------------------------------------------
  /// Make an Ecr with the given position, in meters.
  //-----------------------------------------------------------------------

  Ecr(double X, double Y, double Z)
  {
    position[0] = X;
    position[1] = Y;
    position[2] = Z;
  }

  //-----------------------------------------------------------------------
  /// Create an Ecr with the given position in meters.
  //-----------------------------------------------------------------------

  explicit Ecr(const std::array<double, 3>& Pos) { position = Pos; }

  //-----------------------------------------------------------------------
  /// Default constructor.
  //-----------------------------------------------------------------------

  Ecr() = default;

  std::shared_ptr<CartesianInertial>
  convert_to_ci(const Time& T) const override;

  //-----------------------------------------------------------------------
  /// Create an instance of Ecr.
  //-----------------------------------------------------------------------

  std::shared_ptr<CartesianFixed> create(std::array<double, 3> P) const override
  {
    return std::shared_ptr<CartesianFixed>(new Ecr(P));
  }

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
  /// Matrix to convert Eci to Ecr, including velocity.
  //-----------------------------------------------------------------------

  Matrix<double, 6> cf_to_ci_with_vel(const Time& T) const override
  {
    return CartesianFixed::toolkit_coordinate_interface->to_inertial_with_vel(
        EARTH_NAIF_CODE, T);
  }

  int naif_code() const override { return EARTH_NAIF_CODE; }
  void lat_lon_height(double& Latitude, double& Longitude,
                      double& Height_reference_surface) const override;
  double height_reference_surface() const override;
  Geodetic convert_to_geodetic() const;
  double min_radius_reference_surface() const override;
  double latitude() const override;
  double longitude() const override;
  std::shared_ptr<CartesianFixed> reference_surface_intersect_approximate(
      const CartesianFixedLookVector& Cl,
      double Height_reference_surface = 0) const override;
  void print(std::ostream& Os) const override;
  static Ecr sub_solar_point(const Time& T);
  static double solar_distance(const Time& T);
  static Ecr sub_body_point(int Body_id, const Time& T);
  static double body_distance(int Body_id, const Time& T);
private:
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(Ecr);
