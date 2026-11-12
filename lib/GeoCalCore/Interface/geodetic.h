#ifndef GEODETIC_H
#define GEODETIC_H
#include "ground_coordinate.h"
#include "geocal_exception.h"

namespace GeoCal {
class Ecr; // Forward declaration.

/****************************************************************/ /**
  This is a ground coordinate, represented in Geodetic coordinates.
*******************************************************************/

class Geodetic : public GroundCoordinate {
public:
  enum { EARTH_NAIF_CODE = 399 };
  explicit Geodetic(const GroundCoordinate& Gc);
  boost::shared_ptr<CartesianFixed> convert_to_cf() const override;
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// Make an Geodetic with the given latitude, longitude, and height.
  /// Latitude and longitude are in degrees, height is in meters.
  /// Longitude should be between -180 and 180 and latitude -90 and 90.
  //-----------------------------------------------------------------------

  Geodetic(double Latitude, double Longitude, double Height_ellipsoid = 0)
    : lat_(Latitude), lon_(Longitude), height_ellipsoid_(Height_ellipsoid)
  {
    range_check_inclusive(lat_, -90.0, 90.0);
    range_check_inclusive(lon_, -180.0, 180.0);
  }

  //-----------------------------------------------------------------------
  /// Default constructor.
  //-----------------------------------------------------------------------

  Geodetic() = default;

  //-----------------------------------------------------------------------
  /// Destructor.
  //-----------------------------------------------------------------------

  ~Geodetic() override = default;

  void lat_lon_height(double& Latitude, double& Longitude,
                      double& Height_reference_surface) const override
  {
    Latitude = latitude();
    Longitude = longitude();
    Height_reference_surface = height_reference_surface();
  }

  //-----------------------------------------------------------------------
  /// Height above ellipsoid, in meters.
  //-----------------------------------------------------------------------

  double height_reference_surface() const override { return height_ellipsoid_; }

  //-----------------------------------------------------------------------
  /// Return latitude in degrees. Latitude is -90 to 90.
  //-----------------------------------------------------------------------

  double latitude() const override { return lat_; }

  //-----------------------------------------------------------------------
  /// Return longitude in degrees. Longitude is -180 to 180.
  //-----------------------------------------------------------------------

  double longitude() const override { return lon_; }

  int naif_code() const override { return EARTH_NAIF_CODE; }
private:
  double lat_{};              ///< Latitude, in degrees.
  double lon_{};              ///< Longitude, in degrees.
  double height_ellipsoid_{}; ///< Height above ellipsoid, in meters.
  friend class Ecr;           // This is a friend in order to
  // optimize the conversion of Ecr to
  // Geodetic, which it turns out is a
  // bottleneck in some programs.
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a ground coordinate, represented in Geodetic coordinates.
  This had longitude going from 0 to 360, we have this for handling
  data near the dateline.
*******************************************************************/

class Geodetic360 : public GroundCoordinate {
public:
  enum { EARTH_NAIF_CODE = 399 };
  explicit Geodetic360(const GroundCoordinate& Gc);
  boost::shared_ptr<CartesianFixed> convert_to_cf() const override;
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// Make an Geodetic260 with the given latitude, longitude, and height.
  /// Latitude and longitude are in degrees, height is in meters.
  /// Longitude should be between 0 and 360 and latitude -90 and 90.
  //-----------------------------------------------------------------------

  Geodetic360(double Latitude, double Longitude, double Height_ellipsoid = 0)
    : lat_(Latitude), lon_(Longitude), height_ellipsoid_(Height_ellipsoid)
  {
    range_check_inclusive(lat_, -90.0, 90.0);
    range_check_inclusive(lon_, 0.0, 360.0);
  }

  //-----------------------------------------------------------------------
  /// Default constructor.
  //-----------------------------------------------------------------------

  Geodetic360() = default;

  //-----------------------------------------------------------------------
  /// Destructor.
  //-----------------------------------------------------------------------

  ~Geodetic360() override = default;

  void lat_lon_height(double& Latitude, double& Longitude,
                      double& Height_reference_surface) const override
  {
    Latitude = latitude();
    Longitude = longitude();
    Height_reference_surface = height_reference_surface();
  }

  //-----------------------------------------------------------------------
  /// Height above ellipsoid, in meters.
  //-----------------------------------------------------------------------

  double height_reference_surface() const override { return height_ellipsoid_; }

  //-----------------------------------------------------------------------
  /// Return latitude in degrees. Latitude is -90 to 90.
  //-----------------------------------------------------------------------

  double latitude() const override { return lat_; }

  //-----------------------------------------------------------------------
  /// Return longitude in degrees. Longitude is -180 to 180.
  //-----------------------------------------------------------------------

  double longitude() const override
  {
    double res = lon_;
    if(res >= 180.0)
      res -= 360;
    return res;
  }

  //-----------------------------------------------------------------------
  /// Return longitude in degrees. Longitude is 0 to 360.
  //-----------------------------------------------------------------------

  virtual double longitude360() const { return lon_; }

  int naif_code() const override { return EARTH_NAIF_CODE; }
private:
  double lat_{};              ///< Latitude, in degrees.
  double lon_{};              ///< Longitude, in degrees.
  double height_ellipsoid_{}; ///< Height above ellipsoid, in meters.
  friend class Ecr;           // This is a friend in order to
  // optimize the conversion of Ecr to
  // Geodetic, which it turns out is a
  // bottleneck in some programs.
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a ground coordinate, represented in Geocentric coordinates.
*******************************************************************/

class Geocentric : public GroundCoordinate {
public:
  enum { EARTH_NAIF_CODE = 399 };
  explicit Geocentric(const GroundCoordinate& Gc);
  boost::shared_ptr<CartesianFixed> convert_to_cf() const override;
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// Make an Geocentric with the given latitude, longitude, and height.
  /// Latitude and longitude are in degrees, height is in meters.
  /// Longitude should be between -180 and 180 and latitude -90 and 90.
  //-----------------------------------------------------------------------

  Geocentric(double Latitude, double Longitude, double Height_ellipsoid = 0)
    : lat_(Latitude), lon_(Longitude), height_ellipsoid_(Height_ellipsoid)
  {
    range_check_inclusive(lat_, -90.0, 90.0);
    range_check_inclusive(lon_, -180.0, 180.0);
  }

  //-----------------------------------------------------------------------
  /// Default constructor.
  //-----------------------------------------------------------------------

  Geocentric() = default;

  //-----------------------------------------------------------------------
  /// Destructor.
  //-----------------------------------------------------------------------

  ~Geocentric() override = default;

  //-----------------------------------------------------------------------
  /// Height above ellipsoid, in meters.
  //-----------------------------------------------------------------------

  double height_reference_surface() const override { return height_ellipsoid_; }

  //-----------------------------------------------------------------------
  /// Return latitude in degrees. Latitude is -90 to 90.
  //-----------------------------------------------------------------------

  double latitude() const override { return lat_; }

  //-----------------------------------------------------------------------
  /// Return longitude in degrees. Longitude is -180 to 180.
  //-----------------------------------------------------------------------

  double longitude() const override { return lon_; }

  int naif_code() const override { return EARTH_NAIF_CODE; }
private:
  double earth_radius(double Latitude) const;
  double lat_{};              ///< Latitude, in degrees.
  double lon_{};              ///< Longitude, in degrees.
  double height_ellipsoid_{}; ///< Height above ellipsoid, in meters.
  GEOCAL_SERIALIZABLE();
};
}
GEOCAL_EXPORT_KEY(Geodetic);
GEOCAL_EXPORT_KEY(Geodetic360);
GEOCAL_EXPORT_KEY(Geocentric);
#endif
