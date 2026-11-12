#ifndef LOOK_VECTOR_H
#define LOOK_VECTOR_H
#include "printable.h"
#include "auto_derivative.h"
#include "auto_derivative_quaternion.h"
#include "constant.h"
#include <boost/array.hpp>
#include <boost/math/quaternion.hpp>
namespace GeoCal {
class GroundCoordinate; // Forward declaration.
class Time;

/****************************************************************/ /**
  This is a look vector in an unspecified coordinate system. Derived
  classes specify the coordinate system.
*******************************************************************/

template<class T> class LookVector : public Printable<LookVector<T>> {
public:
  ~LookVector() override = default;

  //-----------------------------------------------------------------------
  /// Look vector. This should be in meters. This gives both a direction
  /// and length.
  //-----------------------------------------------------------------------

  boost::array<T, 3> look_vector{};

  //-----------------------------------------------------------------------
  /// Look vector as a quaternion.
  //-----------------------------------------------------------------------

  boost::math::quaternion<T> look_quaternion() const
  {
    return boost::math::quaternion<T>(0, look_vector[0], look_vector[1],
                                      look_vector[2]);
  }

  //-----------------------------------------------------------------------
  /// Set look vector using a quaternion.
  //-----------------------------------------------------------------------

  void look_quaternion(const boost::math::quaternion<T>& V)
  {
    look_vector[0] = V.R_component_2();
    look_vector[1] = V.R_component_3();
    look_vector[2] = V.R_component_4();
  }

  //-----------------------------------------------------------------------
  /// This is the direction, as a unit vector.
  //-----------------------------------------------------------------------

  boost::array<T, 3> direction() const
  {
    boost::array<T, 3> res{};
    T l = length();
    res[0] = look_vector[0] / l;
    res[1] = look_vector[1] / l;
    res[2] = look_vector[2] / l;
    return res;
  }

  //-----------------------------------------------------------------------
  /// Length of look vector, in meters.
  //-----------------------------------------------------------------------

  T length() const
  {
    return std::sqrt(look_vector[0] * look_vector[0] +
                     look_vector[1] * look_vector[1] +
                     look_vector[2] * look_vector[2]);
  }

  virtual void print(std::ostream& Os) const = 0;
protected:
  //-----------------------------------------------------------------------
  /// Default constructor, protected so we can only make by derived classes.
  //-----------------------------------------------------------------------

  LookVector() = default;

  explicit LookVector(const boost::array<T, 3>& Lv) { look_vector = Lv; }

  LookVector(const T& x, const T& y, const T& z)
  {
    look_vector[0] = x;
    look_vector[1] = y;
    look_vector[2] = z;
  }

  explicit LookVector(const boost::math::quaternion<T>& V)
  {
    look_vector[0] = V.R_component_2();
    look_vector[1] = V.R_component_3();
    look_vector[2] = V.R_component_4();
  }
};

/****************************************************************/ /**
  This is a look vector in an spacecraft coordinates.

  Note that there are different conventions used for the ScLookVector,
  you generally need to know what the convention used by the OrbitData
  is.

  The original MISR convention used +z in the down direction, +x in 
  the generally velocity (along track) direction, and +y finished the
  right hand coordinate system.

  Another convention used (by for example sc2rpc) is +x goes in 
  the sample direction, +y goes in the line direction, and +z points
  down.
*******************************************************************/

class ScLookVector : public LookVector<double> {
public:
  //-----------------------------------------------------------------------
  /// Default constructor. Does not initialize look_vector.
  //-----------------------------------------------------------------------

  ScLookVector() = default;

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit ScLookVector(const boost::array<double, 3>& Lv)
    : LookVector<double>(Lv)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  ScLookVector(double x, double y, double z) : LookVector<double>(x, y, z) {}

  //-----------------------------------------------------------------------
  /// Constructor using quaternion
  //-----------------------------------------------------------------------
  explicit ScLookVector(const boost::math::quaternion<double>& V)
    : LookVector<double>(V)
  {
  }

  ~ScLookVector() override = default;
  void print(std::ostream& Os) const override;

  void field_angle(double& Fa_x_deg, double& Fa_y_deg) const;
  static ScLookVector create_from_field_angle(double Fa_x_deg, double Fa_y_deg);

private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a look vector in an spacecraft coordinates, including
  derivatives 
*******************************************************************/

class ScLookVectorWithDerivative : public LookVector<AutoDerivative<double>> {
public:
  //-----------------------------------------------------------------------
  /// Default constructor. Does not initialize look_vector.
  //-----------------------------------------------------------------------

  ScLookVectorWithDerivative() = default;

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit ScLookVectorWithDerivative(
      const boost::array<AutoDerivative<double>, 3>& Lv)
    : LookVector<AutoDerivative<double>>(Lv)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  ScLookVectorWithDerivative(const AutoDerivative<double>& x,
                             const AutoDerivative<double>& y,
                             const AutoDerivative<double>& z)
    : LookVector<AutoDerivative<double>>(x, y, z)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor using quaternion
  //-----------------------------------------------------------------------
  explicit ScLookVectorWithDerivative(
      const boost::math::quaternion<AutoDerivative<double>>& V)
    : LookVector<AutoDerivative<double>>(V)
  {
  }

  // NOLINTNEXTLINE(google-explicit-constructor): a ScLookVector converts to a constant ScLookVectorWithDerivative
  ScLookVectorWithDerivative(const ScLookVector& Slv)
    : LookVector<AutoDerivative<double>>(Slv.look_vector[0], Slv.look_vector[1],
                                         Slv.look_vector[2])
  {
  }

  ~ScLookVectorWithDerivative() override = default;
  void print(std::ostream& Os) const override;
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a look vector in CartesianInertial coordinates.
*******************************************************************/

class CartesianInertialLookVector : public LookVector<double> {
public:
  //-----------------------------------------------------------------------
  /// Default constructor. Does not initialize look_vector.
  //-----------------------------------------------------------------------

  CartesianInertialLookVector() = default;

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit CartesianInertialLookVector(const boost::array<double, 3>& Lv)
    : LookVector<double>(Lv)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  CartesianInertialLookVector(double x, double y, double z)
    : LookVector<double>(x, y, z)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor using quaternion
  //-----------------------------------------------------------------------
  explicit CartesianInertialLookVector(const boost::math::quaternion<double>& V)
    : LookVector<double>(V)
  {
  }

  ~CartesianInertialLookVector() override = default;
  void print(std::ostream& Os) const override;
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a look vector in CartesianInertial coordinates.
*******************************************************************/

class CartesianInertialLookVectorWithDerivative
  : public LookVector<AutoDerivative<double>> {
public:
  //-----------------------------------------------------------------------
  /// Default constructor. Does not initialize look_vector.
  //-----------------------------------------------------------------------

  CartesianInertialLookVectorWithDerivative() = default;

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit CartesianInertialLookVectorWithDerivative(
      const boost::array<AutoDerivative<double>, 3>& Lv)
    : LookVector<AutoDerivative<double>>(Lv)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  CartesianInertialLookVectorWithDerivative(const AutoDerivative<double>& x,
                                            const AutoDerivative<double>& y,
                                            const AutoDerivative<double>& z)
    : LookVector<AutoDerivative<double>>(x, y, z)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor using quaternion
  //-----------------------------------------------------------------------
  explicit CartesianInertialLookVectorWithDerivative(
      const boost::math::quaternion<AutoDerivative<double>>& V)
    : LookVector<AutoDerivative<double>>(V)
  {
  }

  ~CartesianInertialLookVectorWithDerivative() override = default;
  void print(std::ostream& Os) const override;
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a look vector in CartesianFixed coordinates.
*******************************************************************/

class CartesianFixedLookVector : public LookVector<double> {
public:
  //-----------------------------------------------------------------------
  /// Default constructor. Does not initialize look_vector.
  //-----------------------------------------------------------------------

  CartesianFixedLookVector() = default;

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit CartesianFixedLookVector(const boost::array<double, 3>& Lv)
    : LookVector<double>(Lv)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  CartesianFixedLookVector(double x, double y, double z)
    : LookVector<double>(x, y, z)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor using quaternion
  //-----------------------------------------------------------------------
  explicit CartesianFixedLookVector(const boost::math::quaternion<double>& V)
    : LookVector<double>(V)
  {
  }

  CartesianFixedLookVector(const GroundCoordinate& From,
                           const GroundCoordinate& To);

  ~CartesianFixedLookVector() override = default;
  void print(std::ostream& Os) const override;

  static CartesianFixedLookVector solar_look_vector(const Time& T);
  static CartesianFixedLookVector body_look_vector(int Body_id, const Time& T);
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a look vector in CartesianFixed coordinates.
*******************************************************************/

class CartesianFixedLookVectorWithDerivative
  : public LookVector<AutoDerivative<double>> {
public:
  //-----------------------------------------------------------------------
  /// Default constructor. Does not initialize look_vector.
  //-----------------------------------------------------------------------

  CartesianFixedLookVectorWithDerivative() = default;

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit CartesianFixedLookVectorWithDerivative(
      const boost::array<AutoDerivative<double>, 3>& Lv)
    : LookVector<AutoDerivative<double>>(Lv)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  CartesianFixedLookVectorWithDerivative(const AutoDerivative<double>& x,
                                         const AutoDerivative<double>& y,
                                         const AutoDerivative<double>& z)
    : LookVector<AutoDerivative<double>>(x, y, z)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor using quaternion
  //-----------------------------------------------------------------------

  explicit CartesianFixedLookVectorWithDerivative(
      const boost::math::quaternion<AutoDerivative<double>>& V)
    : LookVector<AutoDerivative<double>>(V)
  {
  }
  ~CartesianFixedLookVectorWithDerivative() override = default;
  void print(std::ostream& Os) const override;
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a look vector in LocalNorth coordinates. Note that there are
  2 common local north coordinate. The first is ENU (for "East, North,
  Up") where the local east axis is 'x', north is 'y' and up is Z. The
  other is NED (for North, East, Down), where local north is 'x', east
  is 'y' and 'z' is down. NED is used commonly for aircraft data
  (see AircraftOrbitData), since you tend to look down. This class 
  is for ENU, e.g., for calculating view zenith and azimuth angles.
*******************************************************************/

class LnLookVector : public LookVector<double> {
public:
  //-----------------------------------------------------------------------
  /// Constructor that translates a CartesianFixedLookVector to a
  /// LnLookVector, using the coordinate system at the given Ref_pt.
  //-----------------------------------------------------------------------

  LnLookVector(const CartesianFixedLookVector& Lv,
               const GroundCoordinate& Ref_pt)
  {
    boost::math::quaternion<double> to_ln = cf_to_enu(Ref_pt);
    look_quaternion(to_ln * Lv.look_quaternion() * conj(to_ln));
  }

  //-----------------------------------------------------------------------
  /// Translate from LnLookVector to CartesianFixedLookVector, using the
  /// coordinate system at the given Ref_pt.
  //-----------------------------------------------------------------------

  CartesianFixedLookVector to_cf(const GroundCoordinate& Ref_pt) const
  {
    boost::math::quaternion<double> to_cf = enu_to_cf(Ref_pt);
    return CartesianFixedLookVector(to_cf * look_quaternion() * conj(to_cf));
  }

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  LnLookVector() = default;

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit LnLookVector(const boost::array<double, 3>& Lv)
    : LookVector<double>(Lv)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  LnLookVector(double x, double y, double z) : LookVector<double>(x, y, z) {}

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit LnLookVector(const boost::math::quaternion<double>& V)
    : LookVector<double>(V)
  {
  }

  ~LnLookVector() override = default;
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// Return view zenith angle in degrees.
  //-----------------------------------------------------------------------

  double view_zenith() const
  {
    return acos(direction()[2]) * Constant::rad_to_deg;
  }

  //-----------------------------------------------------------------------
  /// Return view azimuth angle in degrees.
  //-----------------------------------------------------------------------

  double view_azimuth() const
  {
    return atan2(look_vector[0], look_vector[1]) * Constant::rad_to_deg + 180.0;
  }

  //-----------------------------------------------------------------------
  /// Return quaternion to go from CartesianFixed to ENU coordinates for
  /// the given location.
  //-----------------------------------------------------------------------
  static boost::math::quaternion<double>
  cf_to_enu(const GroundCoordinate& Ref_pt)
  {
    return conj(enu_to_cf(Ref_pt));
  }

  static boost::math::quaternion<double>
  enu_to_cf(const GroundCoordinate& Ref_pt);

  static LnLookVector solar_look_vector(const Time& T,
                                        const GroundCoordinate& Ref_pt);
  static LnLookVector body_look_vector(int Body_id, const Time& T,
                                       const GroundCoordinate& Ref_pt);
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a look vector in LocalNorth coordinates. Note that there are
  2 common local north coordinate. The first is ENU (for "East, North,
  Up") where the local east axis is 'x', north is 'y' and up is Z. The
  other is NED (for North, East, Down), where local north is 'x', east
  is 'y' and 'z' is down. NED is used commonly for aircraft data
  (see AircraftOrbitData), since you tend to look down. This class 
  is for ENU, e.g., for calculating view zenith and azimuth angles.
*******************************************************************/

class LnLookVectorWithDerivative : public LookVector<AutoDerivative<double>> {
public:
  //-----------------------------------------------------------------------
  /// Constructor that translates a CartesianFixedLookVectorWithDerivative to a
  /// LnLookVectorWithDerivative, using the coordinate system at the given Ref_pt.
  //-----------------------------------------------------------------------

  LnLookVectorWithDerivative(const CartesianFixedLookVectorWithDerivative& Lv,
                             const GroundCoordinate& Ref_pt)
  {
    boost::math::quaternion<double> to_ln = LnLookVector::cf_to_enu(Ref_pt);
    look_quaternion(to_ln * Lv.look_quaternion() * conj(to_ln));
  }

  //-----------------------------------------------------------------------
  /// Translate from LnLookVectorWithDerivative to
  /// CartesianFixedLookVectorWithDerivative, using the
  /// coordinate system at the given Ref_pt.
  //-----------------------------------------------------------------------

  CartesianFixedLookVectorWithDerivative
  to_cf(const GroundCoordinate& Ref_pt) const
  {
    boost::math::quaternion<double> to_cf = LnLookVector::enu_to_cf(Ref_pt);
    return CartesianFixedLookVectorWithDerivative(to_cf * look_quaternion() *
                                                  conj(to_cf));
  }

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  LnLookVectorWithDerivative() = default;

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit LnLookVectorWithDerivative(
      const boost::array<AutoDerivative<double>, 3>& Lv)
    : LookVector<AutoDerivative<double>>(Lv)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  LnLookVectorWithDerivative(const AutoDerivative<double>& x,
                             const AutoDerivative<double>& y,
                             const AutoDerivative<double>& z)
    : LookVector<AutoDerivative<double>>(x, y, z)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit LnLookVectorWithDerivative(
      const boost::math::quaternion<AutoDerivative<double>>& V)
    : LookVector<AutoDerivative<double>>(V)
  {
  }

  ~LnLookVectorWithDerivative() override = default;
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// Return view zenith angle in degrees.
  //-----------------------------------------------------------------------

  AutoDerivative<double> view_zenith() const
  {
    return std::acos(direction()[2]) * Constant::rad_to_deg;
  }

  //-----------------------------------------------------------------------
  /// Return view azimuth angle in degrees.
  //-----------------------------------------------------------------------

  AutoDerivative<double> view_azimuth() const
  {
    return std::atan2(look_vector[0], look_vector[1]) * Constant::rad_to_deg +
           180.0;
  }
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a look vector in Detector Coordinate System coordinates
*******************************************************************/

class DcsLookVector : public LookVector<double> {
public:
  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  DcsLookVector() = default;

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit DcsLookVector(const boost::array<double, 3>& Lv)
    : LookVector<double>(Lv)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  DcsLookVector(double x, double y, double z) : LookVector<double>(x, y, z) {}

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit DcsLookVector(const boost::math::quaternion<double>& V)
    : LookVector<double>(V)
  {
  }

  ~DcsLookVector() override = default;
  void print(std::ostream& Os) const override;
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a look vector in Detector Coordinate System coordinates, 
  including derivatives 
*******************************************************************/

class DcsLookVectorWithDerivative : public LookVector<AutoDerivative<double>> {
public:
  //-----------------------------------------------------------------------
  /// Default constructor. Does not initialize look_vector.
  //-----------------------------------------------------------------------

  DcsLookVectorWithDerivative() = default;

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit DcsLookVectorWithDerivative(
      const boost::array<AutoDerivative<double>, 3>& Lv)
    : LookVector<AutoDerivative<double>>(Lv)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  DcsLookVectorWithDerivative(const AutoDerivative<double>& x,
                              const AutoDerivative<double>& y,
                              const AutoDerivative<double>& z)
    : LookVector<AutoDerivative<double>>(x, y, z)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor using quaternion
  //-----------------------------------------------------------------------
  explicit DcsLookVectorWithDerivative(
      const boost::math::quaternion<AutoDerivative<double>>& V)
    : LookVector<AutoDerivative<double>>(V)
  {
  }

  ~DcsLookVectorWithDerivative() override = default;
  void print(std::ostream& Os) const override;
private:
  GEOCAL_SERIALIZABLE();
};

}

GEOCAL_EXPORT_KEY(ScLookVector);
GEOCAL_EXPORT_KEY(ScLookVectorWithDerivative);
GEOCAL_EXPORT_KEY(CartesianInertialLookVector);
GEOCAL_EXPORT_KEY(CartesianInertialLookVectorWithDerivative);
GEOCAL_EXPORT_KEY(CartesianFixedLookVector);
GEOCAL_EXPORT_KEY(CartesianFixedLookVectorWithDerivative);
GEOCAL_EXPORT_KEY(LnLookVector);
GEOCAL_EXPORT_KEY(LnLookVectorWithDerivative);
GEOCAL_EXPORT_KEY(DcsLookVector);
GEOCAL_EXPORT_KEY(DcsLookVectorWithDerivative);
#endif
