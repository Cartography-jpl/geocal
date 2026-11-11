#ifndef VELOCITY_ABERRATION_H
#define VELOCITY_ABERRATION_H
#include "ground_coordinate.h"

namespace GeoCal {
class VelocityAberration : public Printable<VelocityAberration> {
public:
  VelocityAberration() = default;
  ~VelocityAberration() override = default;

  //-----------------------------------------------------------------------
  /// Apply a velocity aberration correction, taking a ground coordinate w/o
  /// aberration. We return the CartesianFixedLookVector including
  /// aberration.
  //-----------------------------------------------------------------------

  virtual CartesianFixedLookVector velocity_aberration_apply(
      const GroundCoordinate& Spacecraft_pos,
      const GroundCoordinate& Gc_no_aberration,
      const boost::array<double, 3>& Velocity_cf) const = 0;

  //-----------------------------------------------------------------------
  /// Reverse of velocity_aberration_apply.
  //-----------------------------------------------------------------------

  virtual CartesianFixedLookVector velocity_aberration_reverse(
      const GroundCoordinate& Spacecraft_pos,
      const GroundCoordinate& Gc_with_aberration,
      const boost::array<double, 3>& Velocity_cf) const = 0;

  //-----------------------------------------------------------------------
  /// Print to a stream.
  //-----------------------------------------------------------------------

  virtual void print(std::ostream& Os) const { Os << "VelocityAberration\n"; }
private:
  GEOCAL_SERIALIZABLE();
};

//-----------------------------------------------------------------------
/// Implementation that doesn't do a correction. This isn't something
/// you would normally want, VelocityAberration is generally an
/// important effect to include. But this can be useful in test code,
/// e.g., for comparing to the MSP library with velocity aberration
/// turned off in order to focus on other differences.
//-----------------------------------------------------------------------

class NoVelocityAberration : public VelocityAberration {
public:
  NoVelocityAberration() = default;
  ~NoVelocityAberration() override = default;
  CartesianFixedLookVector
  velocity_aberration_apply(const GroundCoordinate& Spacecraft_pos,
                            const GroundCoordinate& Gc_no_aberration,
                            [[maybe_unused]] const boost::array<double, 3>&
                                Velocity_cf) const override
  {
    return CartesianFixedLookVector(Spacecraft_pos, Gc_no_aberration);
  }

  //-----------------------------------------------------------------------
  /// Reverse of velocity_aberration_apply.
  //-----------------------------------------------------------------------

  CartesianFixedLookVector
  velocity_aberration_reverse(const GroundCoordinate& Spacecraft_pos,
                              const GroundCoordinate& Gc_with_aberration,
                              [[maybe_unused]] const boost::array<double, 3>&
                                  Velocity_cf) const override
  {
    return CartesianFixedLookVector(Spacecraft_pos, Gc_with_aberration);
  }

  //-----------------------------------------------------------------------
  /// Print to a stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override
  {
    Os << "NoVelocityAberration\n";
  }
private:
  GEOCAL_SERIALIZABLE();
};

//-----------------------------------------------------------------------
/// Implementation that just duplicates the first order velocity
/// aberration that is the default for OrbitData. We have this in
/// the same VelocityAberration framework.
//-----------------------------------------------------------------------

class VelocityAberrationFirstOrder : public VelocityAberration {
public:
  VelocityAberrationFirstOrder() = default;
  ~VelocityAberrationFirstOrder() override = default;
  CartesianFixedLookVector velocity_aberration_apply(
      const GroundCoordinate& Spacecraft_pos,
      const GroundCoordinate& Gc_no_aberration,
      const boost::array<double, 3>& Velocity_cf) const override
  {
    boost::math::quaternion<double> vel_cf(0, Velocity_cf[0], Velocity_cf[1],
                                           Velocity_cf[2]);
    CartesianFixedLookVector lv(Spacecraft_pos, Gc_no_aberration);
    auto cf = lv.look_quaternion();
    double k = lv.length() / Constant::speed_of_light;
    cf -= k * vel_cf;
    return CartesianFixedLookVector(cf);
  }

  //-----------------------------------------------------------------------
  /// Reverse of velocity_aberration_apply.
  //-----------------------------------------------------------------------

  CartesianFixedLookVector velocity_aberration_reverse(
      const GroundCoordinate& Spacecraft_pos,
      const GroundCoordinate& Gc_with_aberration,
      const boost::array<double, 3>& Velocity_cf) const override
  {
    boost::math::quaternion<double> vel_cf(0, Velocity_cf[0], Velocity_cf[1],
                                           Velocity_cf[2]);
    CartesianFixedLookVector lv(Spacecraft_pos, Gc_with_aberration);
    auto cf = lv.look_quaternion();
    double k = lv.length() / Constant::speed_of_light;
    cf += k * vel_cf;
    return CartesianFixedLookVector(cf);
  }

  //-----------------------------------------------------------------------
  /// Print to a stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override
  {
    Os << "VelocityAberrationFirstOrder\n";
  }
private:
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(VelocityAberration);
GEOCAL_EXPORT_KEY(NoVelocityAberration);
GEOCAL_EXPORT_KEY(VelocityAberrationFirstOrder);
#endif
