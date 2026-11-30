#pragma once
#include "ground_coordinate.h"
#include "coordinate_converter.h"
#include "geocal_matrix.h"
#include "array_ad.h"
#include "dem.h"
#include <memory>

namespace GeoCal {
class ImageGroundConnection;
/****************************************************************/ /**
  This is a support class for LocalRectangularCoordinate.
*******************************************************************/

class LocalRcParameter : public Printable<LocalRcParameter> {
public:
  // int: any int value is a valid CoordinateCreation (code checks it)
  enum CoordinateCreation : int {
    FOLLOW_SAMPLE_LOCAL,
    FOLLOW_LINE_LOCAL,
    FOLLOW_SAMPLE_FULL,
    FOLLOW_LINE_FULL
  };
  LocalRcParameter() = default;
  explicit LocalRcParameter(const ImageGroundConnection& Igc, double Height = 0,
                            double Line = -1, double Sample = -1,
                            CoordinateCreation C = FOLLOW_SAMPLE_LOCAL);
  static void check_rc_assumption(const ImageGroundConnection& Igc,
                                  double Height = 0);
  virtual void print(std::ostream& Os) const { Os << "LocalRcParameter\n"; }
  blitz::Array<double, 2> cf_to_rc_arr() const
  {
    blitz::Array<double, 2> res(3, 3);
    for(std::size_t i = 0; i < 3; ++i)
      for(std::size_t j = 0; j < 3; ++j)
        res(static_cast<int>(i), static_cast<int>(j)) = cf_to_rc[i][j];
    return res;
  }
  blitz::Array<double, 1> cf_offset_arr() const
  {
    blitz::Array<double, 1> res(3);
    for(int i = 0; i < 3; ++i)
      res(i) = cf_offset[static_cast<std::size_t>(i)];
    return res;
  }
  Matrix<double, 3> cf_to_rc{};
  std::array<double, 3> cf_offset{};
  std::shared_ptr<CartesianFixed> cf_prototype;
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a local rectangular coordinate system. This is used by
  Rsm as one of its coordinates choices, this is a rotation and 
  offset of a standard CartesianFixed coordinate system such that the
  origin is the at the center of a ImageGroundConnection projection
  to the surface, oriented to Z in in the look direction, X is mostly
  in the scan direction (orthogonal to Z), and Y completes the right 
  handed coordinate system.
*******************************************************************/

class LocalRectangularCoordinate : public GroundCoordinate {
public:
  LocalRectangularCoordinate() = default;
  LocalRectangularCoordinate(const std::shared_ptr<LocalRcParameter>& P,
                             double X, double Y, double Z)
    : parameter(P)
  {
    position[0] = X;
    position[1] = Y;
    position[2] = Z;
  }
  LocalRectangularCoordinate(const std::shared_ptr<LocalRcParameter>& P,
                             const GroundCoordinate& Gc);
  std::shared_ptr<CartesianFixed> convert_to_cf() const override;
  int naif_code() const override { return param().cf_prototype->naif_code(); }
  void print(std::ostream& Os) const override
  {
    Os << "LocalRectangularCoordinate (" << position[0] << ", " << position[1]
       << ", " << position[2] << ")\n";
  }

  //-----------------------------------------------------------------------
  /// Parameters used to describe the LocalRectangularCoordinate system.
  //-----------------------------------------------------------------------

  std::shared_ptr<LocalRcParameter> parameter;

  //-----------------------------------------------------------------------
  /// The parameters; throws if there are none (a default constructed
  /// LocalRectangularCoordinate).
  //-----------------------------------------------------------------------

  const LocalRcParameter& param() const;

  //-----------------------------------------------------------------------
  /// Position
  //-----------------------------------------------------------------------

  std::array<double, 3> position{};
private:
  GEOCAL_SERIALIZABLE();
};

class LocalRcConverter : public CoordinateConverter {
public:
  explicit LocalRcConverter(const std::shared_ptr<LocalRcParameter>& P) : p(P)
  {
  }
  std::shared_ptr<GroundCoordinate>
  convert_from_coordinate(double X, double Y, double Z = 0) const override
  {
    return std::make_shared<LocalRectangularCoordinate>(p, X, Y, Z);
  }
  void convert_to_coordinate(const GroundCoordinate& Gc, double& X, double& Y,
                             double& Z) const override
  {
    LocalRectangularCoordinate c(p, Gc);
    X = c.position[0];
    Y = c.position[1];
    Z = c.position[2];
  }
  ArrayAd<double, 1> convert_to_cf(const AutoDerivative<double>& X,
                                   const AutoDerivative<double>& Y,
                                   const AutoDerivative<double>& Z) const;
  void convert_from_cf(const ArrayAd<double, 1>& Cf, AutoDerivative<double>& X,
                       AutoDerivative<double>& Y,
                       AutoDerivative<double>& Z) const;

  std::shared_ptr<GroundCoordinate>
  create(const GroundCoordinate& Gc) const override
  {
    return std::make_shared<LocalRectangularCoordinate>(p, Gc);
  }
  void convert_to_coordinate(const Geodetic& Gc, double& X, double& Y,
                             double& Z) const override
  {
    LocalRectangularCoordinate c(p, Gc);
    X = c.position[0];
    Y = c.position[1];
    Z = c.position[2];
  }
  bool is_same(const CoordinateConverter& Conv) const override;
  void print(std::ostream& Os) const override { Os << "LocalRcConverter\n"; }
  int naif_code() const override { return p->cf_prototype->naif_code(); }
  const std::shared_ptr<LocalRcParameter>& parameter() const { return p; }
private:
  LocalRcConverter() = default;
  std::shared_ptr<LocalRcParameter> p;
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a Dem that is at a constant Z in a LocalRcConverter 
  coordinate system.
*******************************************************************/

class LocalZDem : public Dem {
public:
  //-----------------------------------------------------------------------
  /// Constructor
  //-----------------------------------------------------------------------
  LocalZDem(const std::shared_ptr<LocalRcConverter>& Cconv, double Z)
    : z_(Z), cconv(Cconv)
  {
  }

  //-----------------------------------------------------------------------
  /// Return height of surface above/below the reference surface (e.g.,
  /// WGS-84 for the earth). Positive means above, negative below. This is
  /// in meters.
  //-----------------------------------------------------------------------

  double height_reference_surface(const GroundCoordinate& Gp) const override
  {
    return surface_point(Gp)->height_reference_surface();
  }

  //-----------------------------------------------------------------------
  /// Return distance to surface directly above/below the given point.
  /// Distance is in meters. Positive means Gp is above the surface,
  /// negative means below.
  //-----------------------------------------------------------------------

  double distance_to_surface(const GroundCoordinate& Gp) const override
  {
    double px, py, pz;
    cconv->convert_to_coordinate(Gp, px, py, pz);
    return pz - z_;
  }
  std::shared_ptr<GroundCoordinate>
  surface_point(const GroundCoordinate& Gp) const override
  {
    double px, py, pz;
    cconv->convert_to_coordinate(Gp, px, py, pz);
    return cconv->convert_from_coordinate(px, py, z_);
  }

  void height_range([[maybe_unused]] const GroundCoordinate& Ulc,
                    [[maybe_unused]] const GroundCoordinate& Lrc,
                    [[maybe_unused]] double& Min_h,
                    [[maybe_unused]] double& Max_h,
                    [[maybe_unused]] double H_pad = 10.0) const override
  {
    // Not real easy for us to implement. We could probably come up
    // with something if this becomes an issue, but we don't use this
    // DEM a lot. For now, just treat this as an error. We can revisit
    // this if this becomes an issue
    throw Exception("Not implemented");
  }

  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override
  {
    Os << "Local RC Z Dem, Z " << z_ << "m \n";
  }

  //-----------------------------------------------------------------------
  /// Return z value used by this object.
  //-----------------------------------------------------------------------

  double z() const { return z_; }

  //-----------------------------------------------------------------------
  /// Return LocalRcConverter
  //-----------------------------------------------------------------------

  const std::shared_ptr<LocalRcConverter>& coordinate_converter() const
  {
    return cconv;
  }
private:
  double z_{};
  std::shared_ptr<LocalRcConverter> cconv;
  LocalZDem() = default;
  GEOCAL_SERIALIZABLE();
};
}
GEOCAL_EXPORT_KEY(LocalRcParameter);
GEOCAL_EXPORT_KEY(LocalRectangularCoordinate);
GEOCAL_EXPORT_KEY(LocalRcConverter);
GEOCAL_EXPORT_KEY(LocalZDem);
