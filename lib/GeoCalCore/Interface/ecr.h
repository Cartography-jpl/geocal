#ifndef ECR_H
#define ECR_H
#include "ground_coordinate.h"

namespace GeoCal {
class Geodetic; // Forward declaration

/****************************************************************/ /**
  This is a ground coordinate, represented in ECR coordinates.
*******************************************************************/

class Ecr : public CartesianFixed {
public:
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

  explicit Ecr(const boost::array<double, 3>& Pos) { position = Pos; }

  //-----------------------------------------------------------------------
  /// Default constructor.
  //-----------------------------------------------------------------------

  Ecr() = default;

  //-----------------------------------------------------------------------
  /// Destructor.
  //-----------------------------------------------------------------------

  ~Ecr() override = default;

  boost::shared_ptr<CartesianInertial>
  convert_to_ci(const Time& T) const override;

  //-----------------------------------------------------------------------
  /// Create an instance of Ecr.
  //-----------------------------------------------------------------------

  boost::shared_ptr<CartesianFixed>
  create(boost::array<double, 3> P) const override
  {
    return boost::shared_ptr<CartesianFixed>(new Ecr(P));
  }

  //-----------------------------------------------------------------------
  /// Matrix to convert Eci to Ecr. The transpose of this will convert
  /// Ecr to Eci.
  //-----------------------------------------------------------------------

  void ci_to_cf(const Time& T, double Ci_to_cf[3][3]) const override
  {
    CartesianFixed::toolkit_coordinate_interface->to_fixed(EARTH_NAIF_CODE, T,
                                                           Ci_to_cf);
  }

  //-----------------------------------------------------------------------
  /// Matrix to convert Eci to Ecr, including velocity.
  //-----------------------------------------------------------------------

  void cf_to_ci_with_vel(const Time& T, double Cf_to_ci[6][6]) const override
  {
    CartesianFixed::toolkit_coordinate_interface->to_inertial_with_vel(
        EARTH_NAIF_CODE, T, Cf_to_ci);
  }

  int naif_code() const override { return EARTH_NAIF_CODE; }
  void lat_lon_height(double& Latitude, double& Longitude,
                      double& Height_reference_surface) const override;
  double height_reference_surface() const override;
  Geodetic convert_to_geodetic() const;
  double min_radius_reference_surface() const override;
  double latitude() const override;
  double longitude() const override;
  boost::shared_ptr<CartesianFixed> reference_surface_intersect_approximate(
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
#endif
