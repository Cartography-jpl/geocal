#pragma once
#include "printable.h"
#include "look_vector.h"
#include "ground_coordinate.h"
#include "observer.h"
#include "camera.h"
#include "dem.h"
#include "geocal_autoderivative_quaternion.h"
#include "velocity_aberration.h"
#include "refraction.h"
#include <boost/math/quaternion.hpp>
#include <blitz/array.h>
#include <atomic>
#include <mutex>
#include <utility>
#include <vector>

namespace GeoCal {

class QuaternionOrbitData;

/****************************************************************/ /**
  This class is used to convert ScLookVector,
  CartesianInertialLookVector and CartesianFixedLookVector to and 
  from each other at a given time.

  Note that there are different conventions for the definition of the
  ScLookVector.

  The original MISR convention used +z in the down direction, +x in 
  the generally velocity (along track) direction, and +y finished the
  right hand coordinate system.

  Another convention used (by for example sc2rpc) is +x goes in 
  the sample direction, +y goes in the line direction, and +z points
  down.
*******************************************************************/

class OrbitData : public Printable<OrbitData> {
public:
  //-----------------------------------------------------------------------
  /// Convert from ScLookVector to CartesianInertialLookVector.
  //-----------------------------------------------------------------------

  virtual CartesianInertialLookVector
  ci_look_vector(const ScLookVector& Sl,
                 bool Include_velocity_aberration = true) const = 0;

  //-----------------------------------------------------------------------
  /// Convert from ScLookVector to CartesianInertialLookVector.
  //-----------------------------------------------------------------------

  virtual CartesianInertialLookVectorWithDerivative
  ci_look_vector(const ScLookVectorWithDerivative& Sl,
                 bool Include_velocity_aberration = true) const = 0;

  //-----------------------------------------------------------------------
  /// Convert from ScLookVector to CartesianFixedLookVector.
  //-----------------------------------------------------------------------

  virtual CartesianFixedLookVector
  cf_look_vector(const ScLookVector& Sl,
                 bool Include_velocity_aberration = true) const = 0;

  //-----------------------------------------------------------------------
  /// Convert from ScLookVector to CartesianFixedLookVector.
  //-----------------------------------------------------------------------

  virtual CartesianFixedLookVectorWithDerivative
  cf_look_vector(const ScLookVectorWithDerivative& Sl,
                 bool Include_velocity_aberration = true) const = 0;

  FrameCoordinate frame_coordinate(
      const GroundCoordinate& Gc, const Camera& C, int Band = 0,
      const std::shared_ptr<Refraction>& Ref = std::shared_ptr<Refraction>(),
      const std::shared_ptr<VelocityAberration>& Vabb =
          std::shared_ptr<VelocityAberration>()) const;
  FrameCoordinateWithDerivative frame_coordinate_with_derivative(
      const GroundCoordinate& Gc, const Camera& C, int Band = 0,
      const std::shared_ptr<Refraction>& Ref = std::shared_ptr<Refraction>(),
      const std::shared_ptr<VelocityAberration>& Vabb =
          std::shared_ptr<VelocityAberration>()) const;
  std::vector<std::shared_ptr<GroundCoordinate>>
  footprint(const Camera& C, const Dem& D, double Resolution = 30, int Band = 0,
            double Max_height = 9000) const;
  std::shared_ptr<CartesianFixed> surface_intersect(
      const Camera& C, const FrameCoordinate& Fc, const Dem& D,
      double Resolution = 30, int Band = 0, double Max_height = 9000,
      const std::shared_ptr<Refraction>& Ref = std::shared_ptr<Refraction>(),
      const std::shared_ptr<VelocityAberration>& Vabb =
          std::shared_ptr<VelocityAberration>()) const;
  std::shared_ptr<CartesianFixed> reference_surface_intersect_approximate(
      const Camera& C, const FrameCoordinate& Fc, int Band = 0,
      double Height_reference_surface = 0.0,
      const std::shared_ptr<Refraction>& Ref = std::shared_ptr<Refraction>(),
      const std::shared_ptr<VelocityAberration>& Vabb =
          std::shared_ptr<VelocityAberration>()) const;
  CartesianFixedLookVector
  cf_look_vector_corrected(const ScLookVector& Sl,
                           const std::shared_ptr<Refraction>& Ref,
                           const std::shared_ptr<VelocityAberration>& Vabb,
                           double Height_reference_surface = 0.0) const;

  double resolution_meter(const Camera& C, int Band = 0) const;
  double resolution_meter(const Camera& C, const FrameCoordinate& Fc,
                          int Band = 0) const;

  //-----------------------------------------------------------------------
  /// Do we prefer using CartesianFixed for the position or not? Note
  /// that that class can always return either CartesianFixed or
  /// CartesianInertial, but one or the other might be preferred because
  /// the underlying data is already in that format.
  //-----------------------------------------------------------------------

  virtual bool prefer_cf() const = 0;

  //-----------------------------------------------------------------------
  /// Find the ScLookVector that sees a given point.
  //-----------------------------------------------------------------------

  virtual ScLookVector sc_look_vector(
      const CartesianFixed& Gc,
      const std::shared_ptr<Refraction>& Ref = std::shared_ptr<Refraction>(),
      const std::shared_ptr<VelocityAberration>& Vabb =
          std::shared_ptr<VelocityAberration>()) const = 0;
  virtual ScLookVectorWithDerivative sc_look_vector_with_derivative(
      const CartesianFixed& Gc,
      const std::shared_ptr<Refraction>& Ref = std::shared_ptr<Refraction>(),
      const std::shared_ptr<VelocityAberration>& Vabb =
          std::shared_ptr<VelocityAberration>()) const = 0;

  //-----------------------------------------------------------------------
  /// Convert from CartesianInertialLookVector to ScLookVector.
  //-----------------------------------------------------------------------

  virtual ScLookVector
  sc_look_vector(const CartesianInertialLookVector& Ci,
                 bool Include_velocity_aberration = true) const = 0;

  //-----------------------------------------------------------------------
  /// Convert from CartesianInertialLookVector to ScLookVector.
  //-----------------------------------------------------------------------

  virtual ScLookVectorWithDerivative
  sc_look_vector(const CartesianInertialLookVectorWithDerivative& Ci,
                 bool Include_velocity_aberration = true) const = 0;

  //-----------------------------------------------------------------------
  /// Convert from CartesianFixedLookVector to ScLookVector.
  //-----------------------------------------------------------------------

  virtual ScLookVector
  sc_look_vector(const CartesianFixedLookVector& Cf,
                 bool Include_velocity_aberration = true) const = 0;

  //-----------------------------------------------------------------------
  /// Convert from CartesianFixedLookVector to ScLookVector.
  //-----------------------------------------------------------------------

  virtual ScLookVectorWithDerivative
  sc_look_vector(const CartesianFixedLookVectorWithDerivative& Cf,
                 bool Include_velocity_aberration = true) const = 0;

  //-----------------------------------------------------------------------
  /// Return position as a pointer.
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<CartesianInertial> position_ci() const = 0;

  //-----------------------------------------------------------------------
  /// Return position as a pointer.
  //-----------------------------------------------------------------------

  virtual std::array<AutoDerivative<double>, 3>
  position_ci_with_derivative() const = 0;

  //-----------------------------------------------------------------------
  /// Return position as a pointer.
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<CartesianFixed> position_cf() const = 0;

  //-----------------------------------------------------------------------
  /// Return position as a pointer.
  //-----------------------------------------------------------------------

  virtual std::array<AutoDerivative<double>, 3>
  position_cf_with_derivative() const = 0;

  //-----------------------------------------------------------------------
  /// Return velocity. This is in meters per second, in same
  /// CartesianInertial coordinate system as position (e.g., ECI).
  //-----------------------------------------------------------------------

  virtual std::array<double, 3> velocity_ci() const = 0;

  //-----------------------------------------------------------------------
  /// Return velocity. This is in meters per second, in same
  /// CartesianInertial coordinate system as position (e.g., ECI).
  //-----------------------------------------------------------------------

  virtual std::array<AutoDerivative<double>, 3>
  velocity_ci_with_derivative() const = 0;

  //-----------------------------------------------------------------------
  /// Return velocity. This is in meters per second, in same
  /// CartesianFixed coordinate system as position (e.g., ECR).
  //-----------------------------------------------------------------------

  virtual std::array<double, 3> velocity_cf() const = 0;

  //-----------------------------------------------------------------------
  /// Return velocity. This is in meters per second, in same
  /// CartesianFixed coordinate system as position (e.g., ECI).
  //-----------------------------------------------------------------------

  virtual std::array<AutoDerivative<double>, 3>
  velocity_cf_with_derivative() const = 0;

  //-----------------------------------------------------------------------
  /// Return Time of OrbitData.
  //-----------------------------------------------------------------------

  virtual Time time() const = 0;

  //-----------------------------------------------------------------------
  /// Return TimeWithDerivative of OrbitData.
  //-----------------------------------------------------------------------

  virtual TimeWithDerivative time_with_derivative() const = 0;

  virtual void print(std::ostream& Os) const = 0;
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This class implements the most common way of doing OrbitData
  conversions, which just uses fixed quaternions.
								 
  This accounts for both the orientation of the spacecraft relative to the
  planet, as well as the aberration of light (a small correction due
  to the movement of the spacecraft relative to the planet).

  This does *not* account for atmospheric refraction. Depending on the
  zenith angle, this can be somewhat important for satellites. From
  the approximate atmospheric model described in "Theoretical Basis of
  the SDP Toolkit Geolocation package for the ECS", Table 6-5 the
  linear displacement for a zenith angle of 10 is 0.549 meters, 20
  degrees is 1.223 meters, and 30 degrees is 2.221.

  The refraction calculation can be handled by an instance of the 
  Refraction class (e.g., RefractionMsp). This is handled outside of
  the class - so we return look vectors before correcting for
  refraction.

  The velocity aberration includes a couple of approximations to
  enable it to run faster:

  1. We only include the first order terms in v/c.
  2. We ignore the rotation of the planet for the
     CartesianFixedLookVector, using the velocity_cf() as an
     approximation to the relative velocity of the target.

  This approximation is pretty good, it introduces small ~1m errors
  for a typical orbit on the Earth.

  For high precision work (e.g, 0.5 m pixels of WV-2) this might not
  be sufficient. For those cases, you can request that the Orbit *not*
  perform its approximate velocity aberration correction and then
  handle this correction separately (similar to how Refraction is
  handled).

  We need to have one of the toolkit available if we want to convert
  for the CartesianFixed coordinates used by this class to 
  CartesianInertial. If you stick to working with CartesianFixed only,
  you can avoid the need of using one of these toolkits.

  Note that we allow most pieces of this to be AutoDerivative, useful
  for propagating jacobians. By convention an Orbit uses the
  AutoDerivative if orbit_data is called with a TimeWithDerivative,
  but doesn't if it isn't. This means the AutoDerivative can be
  available, but if not needed we save time by not calculating these. 

  Thread safety: the const functions can be called from several
  threads at once. The rotation between CartesianInertial and
  CartesianFixed (with the CartesianInertial position and velocity) is
  calculated the first time it's needed, once, under a lock. The
  functions that change the object (sc_to_cf, sc_to_ci, initialize,
  and loading from an archive) can't be called while another thread
  uses it.

  interpolate, and the constructors that perturb an existing object,
  use the CartesianInertial values of the objects they are given if
  those have them, and otherwise leave the new object to calculate its
  own. The two differ slightly. So if a shared object made from
  CartesianFixed data gets its CartesianInertial values while other
  threads use it, their results can depend on whether they came first.
  (interpolate also fills in t2's values when t1 has them.) Objects made
  from CartesianInertial data always have them.
*******************************************************************/

class QuaternionOrbitData : public OrbitData {
public:
  GEOCAL_THREAD_SAFE(QuaternionOrbitData)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    // pos_ci isn't listed: fill_in_ci_to_cf may set it while we walk.
    thread_safety_add(Res, pos);
  }
  QuaternionOrbitData(
      const QuaternionOrbitData& Start,
      const std::array<AutoDerivative<double>, 3>& Pos_off,
      const boost::math::quaternion<AutoDerivative<double>>& Sc_to_sc_corr);

  ~QuaternionOrbitData() override = default;
  QuaternionOrbitData(const QuaternionOrbitData& Start,
                      const std::array<double, 3>& Pos_off,
                      const boost::math::quaternion<double>& Sc_to_sc_corr);
  QuaternionOrbitData(const Time& Tm,
                      const std::shared_ptr<CartesianFixed>& pos_cf,
                      const std::array<double, 3>& vel_fixed,
                      const boost::math::quaternion<double>& sc_to_cf_q);
  QuaternionOrbitData(
      TimeWithDerivative Tm, const std::shared_ptr<CartesianFixed>& pos_cf,
      const std::array<AutoDerivative<double>, 3>& pos_cf_with_der,
      const std::array<AutoDerivative<double>, 3>& vel_fixed,
      const boost::math::quaternion<AutoDerivative<double>>& sc_to_cf_q);
  QuaternionOrbitData(const Time& Tm,
                      const std::shared_ptr<CartesianInertial>& pos_ci,
                      const std::array<double, 3>& vel_inertial,
                      const boost::math::quaternion<double>& sc_to_ci_q);
  QuaternionOrbitData(
      const TimeWithDerivative& Tm,
      const std::shared_ptr<CartesianInertial>& pos_ci,
      const std::array<AutoDerivative<double>, 3>& pos_ci_with_der,
      const std::array<AutoDerivative<double>, 3>& vel_inertial,
      const boost::math::quaternion<AutoDerivative<double>>& sc_to_ci_q);
  QuaternionOrbitData(const QuaternionOrbitData& V);
  QuaternionOrbitData& operator=(const QuaternionOrbitData&) = delete;

  CartesianInertialLookVector
  ci_look_vector(const ScLookVector& Sl,
                 bool Include_velocity_aberration = true) const override;
  CartesianInertialLookVectorWithDerivative
  ci_look_vector(const ScLookVectorWithDerivative& Sl,
                 bool Include_velocity_aberration = true) const override;
  CartesianFixedLookVector
  cf_look_vector(const ScLookVector& Sl,
                 bool Include_velocity_aberration = true) const override;
  CartesianFixedLookVectorWithDerivative
  cf_look_vector(const ScLookVectorWithDerivative& Sl,
                 bool Include_velocity_aberration = true) const override;
  ScLookVector
  sc_look_vector(const CartesianInertialLookVector& Ci,
                 bool Include_velocity_aberration = true) const override;
  ScLookVectorWithDerivative
  sc_look_vector(const CartesianInertialLookVectorWithDerivative& Ci,
                 bool Include_velocity_aberration = true) const override;
  ScLookVector
  sc_look_vector(const CartesianFixedLookVector& Cf,
                 bool Include_velocity_aberration = true) const override;
  std::shared_ptr<CartesianFixed>
  uncorrected_point(const CartesianFixed& Gc,
                    const std::shared_ptr<Refraction>& Ref) const;
  ScLookVectorWithDerivative
  sc_look_vector(const CartesianFixedLookVectorWithDerivative& Cf,
                 bool Include_velocity_aberration = true) const override;
  ScLookVector sc_look_vector(
      const CartesianFixed& Gc,
      const std::shared_ptr<Refraction>& Ref = std::shared_ptr<Refraction>(),
      const std::shared_ptr<VelocityAberration>& Vabb =
          std::shared_ptr<VelocityAberration>()) const override;
  ScLookVectorWithDerivative sc_look_vector_with_derivative(
      const CartesianFixed& Gc,
      const std::shared_ptr<Refraction>& Ref = std::shared_ptr<Refraction>(),
      const std::shared_ptr<VelocityAberration>& Vabb =
          std::shared_ptr<VelocityAberration>()) const override;

  //-----------------------------------------------------------------------
  /// Return position as a ptr.
  //-----------------------------------------------------------------------

  std::shared_ptr<CartesianInertial> position_ci() const override
  {
    fill_in_ci_to_cf();
    return pos_ci;
  }

  //-----------------------------------------------------------------------
  /// Return position as a pointer.
  //-----------------------------------------------------------------------

  std::array<AutoDerivative<double>, 3>
  position_ci_with_derivative() const override
  {
    fill_in_ci_to_cf();
    std::array<AutoDerivative<double>, 3> res = {
        {pos_ci_with_der.R_component_2(), pos_ci_with_der.R_component_3(),
         pos_ci_with_der.R_component_4()}};
    return res;
  }

  //-----------------------------------------------------------------------
  /// Return position as a ptr.
  //-----------------------------------------------------------------------

  // sc_look_vector, sc_look_vector_with_derivative and uncorrected_point
  // read pos directly (a copy of the shared_ptr per pixel costs threads
  // their speed up): a subclass overriding this isn't used by them.
  std::shared_ptr<CartesianFixed> position_cf() const override { return pos; }

  //-----------------------------------------------------------------------
  /// Return position as a ptr.
  //-----------------------------------------------------------------------

  std::array<AutoDerivative<double>, 3>
  position_cf_with_derivative() const override
  {
    std::array<AutoDerivative<double>, 3> res = {
        {pos_with_der.R_component_2(), pos_with_der.R_component_3(),
         pos_with_der.R_component_4()}};
    return res;
  }

  std::array<double, 3> velocity_ci() const override;
  std::array<AutoDerivative<double>, 3>
  velocity_ci_with_derivative() const override;
  std::array<double, 3> velocity_cf() const override;
  std::array<AutoDerivative<double>, 3>
  velocity_cf_with_derivative() const override;

  //-----------------------------------------------------------------------
  /// Return Time of OrbitData.
  //-----------------------------------------------------------------------

  Time time() const override { return tm.value(); }
  TimeWithDerivative time_with_derivative() const override { return tm; }
  void print(std::ostream& Os) const override;
  static std::shared_ptr<QuaternionOrbitData>
  interpolate(const QuaternionOrbitData& t1, const QuaternionOrbitData& t2,
              const TimeWithDerivative& tm, bool Extrapolation_ok = false);
  static std::shared_ptr<QuaternionOrbitData>
  interpolate(const QuaternionOrbitData& t1, const QuaternionOrbitData& t2,
              const Time& tm, bool Extrapolation_ok = false);

  //-----------------------------------------------------------------------
  /// Return the quaternion used to go from spacecraft to cartesian inertial
  //-----------------------------------------------------------------------

  boost::math::quaternion<double> sc_to_ci() const
  {
    return conj(ci_to_cf()) * sc_to_cf_;
  }
  void sc_to_ci(const boost::math::quaternion<double>& sc_to_ci_q);

  //-----------------------------------------------------------------------
  /// Return the quaternion used to go from spacecraft to cartesian inertial
  //-----------------------------------------------------------------------

  boost::math::quaternion<AutoDerivative<double>>
  sc_to_ci_with_derivative() const
  {
    return conj(ci_to_cf_with_derivative()) * sc_to_cf_with_der;
  }
  void sc_to_ci_with_derivative(
      const boost::math::quaternion<AutoDerivative<double>>& sc_to_ci_q);

  //-----------------------------------------------------------------------
  /// Return the quaternion used to go from spacecraft to cartesian fixed.
  //-----------------------------------------------------------------------

  boost::math::quaternion<double> sc_to_cf() const { return sc_to_cf_; }

  //-----------------------------------------------------------------------
  /// Set the quaternion used to go from spacecraft to cartesian fixed.
  //-----------------------------------------------------------------------

  void sc_to_cf(const boost::math::quaternion<double>& Sc_to_cf)
  {
    sc_to_cf_ = Sc_to_cf;
    sc_to_cf_with_der = sc_to_cf_;
  }

  //-----------------------------------------------------------------------
  /// Return the quaternion used to go from spacecraft to cartesian fixed.
  //-----------------------------------------------------------------------

  boost::math::quaternion<AutoDerivative<double>>
  sc_to_cf_with_derivative() const
  {
    return sc_to_cf_with_der;
  }

  void sc_to_cf_with_derivative(
      const boost::math::quaternion<AutoDerivative<double>>& Sc_to_cf)
  {
    sc_to_cf_ = value(Sc_to_cf);
    sc_to_cf_with_der = Sc_to_cf;
  }

  //-----------------------------------------------------------------------
  /// Was this created form the cartesian fixed version of the
  /// constructor? This is intended for use by python when we pickle
  /// this object so we know which constructor to call. It probably
  /// isn't of interest to anything else.
  //-----------------------------------------------------------------------

  bool from_cf() const { return from_cf_; }
  bool prefer_cf() const override { return from_cf_; }
protected:
  //-----------------------------------------------------------------------
  /// Default constructor. Derived classes should call initialize before
  /// finishing their constructor.
  //-----------------------------------------------------------------------

  QuaternionOrbitData() = default;

  void initialize(const Time& Tm, const std::shared_ptr<CartesianFixed>& pos_cf,
                  const std::array<double, 3>& vel_fixed,
                  const boost::math::quaternion<double>& sc_to_cf_q);
  void
  initialize(const TimeWithDerivative& Tm,
             const std::shared_ptr<CartesianFixed>& pos_cf,
             const std::array<AutoDerivative<double>, 3>& pos_cf_with_der,
             const std::array<AutoDerivative<double>, 3>& vel_fixed,
             const boost::math::quaternion<AutoDerivative<double>>& sc_to_cf_q);
  void initialize(const Time& Tm,
                  const std::shared_ptr<CartesianInertial>& pos_ci,
                  const std::array<double, 3>& vel_inertial,
                  const boost::math::quaternion<double>& sc_to_ci_q);
  void
  initialize(const TimeWithDerivative& Tm,
             const std::shared_ptr<CartesianInertial>& pos_ci,
             const std::array<AutoDerivative<double>, 3>& pos_ci_with_der,
             const std::array<AutoDerivative<double>, 3>& vel_inertial,
             const boost::math::quaternion<AutoDerivative<double>>& sc_to_ci_q);


private:
  TimeWithDerivative tm; ///< Time of OrbitData.
  std::shared_ptr<CartesianFixed> pos;
  ///< Position
  boost::math::quaternion<AutoDerivative<double>> pos_with_der;
  boost::math::quaternion<double> vel_cf; ///< Velocity, in m/s
  boost::math::quaternion<AutoDerivative<double>> vel_cf_with_der;
  boost::math::quaternion<double> sc_to_cf_;
  ///< Quaternion to go from
  ///ScLookVector to
  ///CartesianFixed.
  boost::math::quaternion<AutoDerivative<double>> sc_to_cf_with_der;

  bool from_cf_{};

  //-----------------------------------------------------------------------
  /// We create ci_to_cf on demand. This means if we don't do any
  /// conversion to CartesianInertial coordinates we don't generate
  /// this. In particular this means we don't require the use of one of
  /// the toolkits (such as SPICE or SDP).
  //-----------------------------------------------------------------------

  boost::math::quaternion<double>& ci_to_cf() const
  {
    fill_in_ci_to_cf();
    return ci_to_cf_;
  }

  boost::math::quaternion<AutoDerivative<double>>&
  ci_to_cf_with_derivative() const
  {
    fill_in_ci_to_cf();
    return ci_to_cf_der_;
  }
  void fill_in_ci_to_cf() const;
  // The values below are filled in once by fill_in_ci_to_cf, under
  // ci_to_cf_mutex; have_ci_to_cf is set (a release store) after them.
  mutable std::atomic<bool> have_ci_to_cf{false};
  mutable std::mutex ci_to_cf_mutex;
  mutable boost::math::quaternion<double> ci_to_cf_;
  mutable boost::math::quaternion<AutoDerivative<double>> ci_to_cf_der_;
  mutable std::shared_ptr<CartesianInertial> pos_ci;
  ///< Position
  mutable boost::math::quaternion<AutoDerivative<double>> pos_ci_with_der;
  mutable boost::math::quaternion<double> vel_ci;
  mutable boost::math::quaternion<AutoDerivative<double>> vel_ci_with_der;

  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
   This class is used to model orbit data, allowing conversions from
   spacecraft coordinates to CartesianInertial and CartesianFixed 
   coordinates.

   This class is used to return orbit data at a given time. OrbitData
   is a class that is able to convert from spacecraft coordinates to
   CartesianInertial coordinates and vice-versa at a given time, as
   well as giving the platforms position.

   As an optimization, methods for direct conversion from 
   spacecraft coordinates to CartesianInertial and vice-versa, which
   don't use the intermediate OrbitData classes, are supplied.
   The default methods just use the OrbitData methods, but derived
   classes can supply more optimized versions of these methods.

   See QuaternionOrbitData for a discussion of Refraction and velocity 
   aberration corrections.

   An orbit has a min_time() and a max_time() that orbit data is
   available for. Requesting data outside of this range will cause an
   exception to be thrown. For Time T, we must have 
   min_time() <= T < max_time().

  Thread safety: depends on the derived class (see its comment). Most
  orbits fill in their data lazily, so they aren't safe to share between
  threads even through the const functions. A python subclass is never
  thread safe.
*******************************************************************/

class Orbit : public Printable<Orbit>,
              public Observable<Orbit>,
              public WithParameter {
public:
  //-----------------------------------------------------------------------
  /// Constructor. The Orbit is valid for the given range of minimum to
  /// maximum time.
  //-----------------------------------------------------------------------

  explicit Orbit(Time Min_time = Time::min_valid_time,
                 Time Max_time = Time::max_valid_time)
    : min_tm(std::move(Min_time)), max_tm(std::move(Max_time))
  {
  }

  void add_observer(Observer<Orbit>& Obs) override
  {
    add_observer_do(Obs, *this);
  }
  void remove_observer(Observer<Orbit>& Obs) override
  {
    remove_observer_do(Obs, *this);
  }

  //-----------------------------------------------------------------------
  /// Give the frame coordinates that a particular point on the ground
  /// is seen.
  //-----------------------------------------------------------------------

  FrameCoordinate frame_coordinate(
      Time T, const GroundCoordinate& Gc, const Camera& C, int Band = 0,
      const std::shared_ptr<Refraction>& Ref = std::shared_ptr<Refraction>(),
      const std::shared_ptr<VelocityAberration>& Vabb =
          std::shared_ptr<VelocityAberration>()) const
  {
    return orbit_data(std::move(T))->frame_coordinate(Gc, C, Band, Ref, Vabb);
  }

  //-----------------------------------------------------------------------
  /// Give the frame coordinates that a particular point on the ground
  /// is seen.
  //-----------------------------------------------------------------------

  FrameCoordinateWithDerivative frame_coordinate_with_derivative(
      const TimeWithDerivative& T, const GroundCoordinate& Gc, const Camera& C,
      int Band = 0,
      const std::shared_ptr<Refraction>& Ref = std::shared_ptr<Refraction>(),
      const std::shared_ptr<VelocityAberration>& Vabb =
          std::shared_ptr<VelocityAberration>()) const
  {
    return orbit_data(T)->frame_coordinate_with_derivative(Gc, C, Band, Ref,
                                                           Vabb);
  }

  //-----------------------------------------------------------------------
  /// Return location on the reference surface that a particular frame
  /// coordinate is seen. This is approximate, in the same way
  /// CartesianFixed::reference_intersect_approximate is approximate.
  //-----------------------------------------------------------------------

  std::shared_ptr<CartesianFixed> reference_surface_intersect_approximate(
      Time T, const Camera& C, const FrameCoordinate& Fc, int Band = 0,
      double Height_reference_surface = 0.0) const
  {
    return orbit_data(std::move(T))
        ->reference_surface_intersect_approximate(C, Fc, Band,
                                                  Height_reference_surface);
  }

  //-----------------------------------------------------------------------
  /// Convert from ScLookVector to CartesianInertialLookVector for the
  /// given time. We should have min_time() <= T < max_time().
  //-----------------------------------------------------------------------

  virtual CartesianInertialLookVector
  ci_look_vector(Time T, const ScLookVector& Sl) const
  {
    return orbit_data(std::move(T))->ci_look_vector(Sl);
  }

  virtual CartesianInertialLookVectorWithDerivative
  ci_look_vector(const TimeWithDerivative& T,
                 const ScLookVectorWithDerivative& Sl) const
  {
    return orbit_data(T)->ci_look_vector(Sl);
  }

  //-----------------------------------------------------------------------
  /// Convert from ScLookVector to CartesianFixedLookVector for the
  /// given time. We should have min_time() <= T < max_time().
  //-----------------------------------------------------------------------

  virtual CartesianFixedLookVector cf_look_vector(Time T,
                                                  const ScLookVector& Sl) const
  {
    return orbit_data(std::move(T))->cf_look_vector(Sl);
  }

  virtual CartesianFixedLookVectorWithDerivative
  cf_look_vector(const TimeWithDerivative& T,
                 const ScLookVectorWithDerivative& Sl) const
  {
    return orbit_data(T)->cf_look_vector(Sl);
  }

  //-----------------------------------------------------------------------
  /// Convert from CartesianInertialLookVector to ScLookVector for the
  /// given time. We should have min_time() <= T < max_time().
  //-----------------------------------------------------------------------

  virtual ScLookVector
  sc_look_vector(Time T, const CartesianInertialLookVector& Ci) const
  {
    return orbit_data(std::move(T))->sc_look_vector(Ci);
  }
  virtual ScLookVectorWithDerivative
  sc_look_vector(const TimeWithDerivative& T,
                 const CartesianInertialLookVectorWithDerivative& Ci) const
  {
    return orbit_data(T)->sc_look_vector(Ci);
  }

  //-----------------------------------------------------------------------
  /// Convert from CartesianFixedLookVector to ScLookVector for the
  /// given time. We should have min_time() <= T < max_time().
  //-----------------------------------------------------------------------

  virtual ScLookVector sc_look_vector(Time T,
                                      const CartesianFixedLookVector& Cf) const
  {
    return orbit_data(std::move(T))->sc_look_vector(Cf);
  }

  virtual ScLookVectorWithDerivative
  sc_look_vector(const TimeWithDerivative& T,
                 const CartesianFixedLookVectorWithDerivative& Cf) const
  {
    return orbit_data(T)->sc_look_vector(Cf);
  }

  //-----------------------------------------------------------------------
  /// Return ScLookVector that sees a given point.
  //-----------------------------------------------------------------------

  virtual ScLookVector sc_look_vector(
      Time T, const CartesianFixed& Pt,
      const std::shared_ptr<Refraction>& Ref = std::shared_ptr<Refraction>(),
      const std::shared_ptr<VelocityAberration>& Vabb =
          std::shared_ptr<VelocityAberration>()) const
  {
    return orbit_data(std::move(T))->sc_look_vector(Pt, Ref, Vabb);
  }

  //-----------------------------------------------------------------------
  /// Return position at given time. We should have min_time() <= T <
  /// max_time().
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<CartesianInertial> position_ci(Time T) const
  {
    return orbit_data(std::move(T))->position_ci();
  }

  virtual std::array<AutoDerivative<double>, 3>
  position_ci_with_derivative(const TimeWithDerivative& T) const
  {
    return orbit_data(T)->position_ci_with_derivative();
  }

  //-----------------------------------------------------------------------
  /// Return position at given time. We should have min_time() <= T <
  /// max_time().
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<CartesianFixed> position_cf(Time T) const
  {
    return orbit_data(std::move(T))->position_cf();
  }

  virtual std::array<AutoDerivative<double>, 3>
  position_cf_with_derivative(const TimeWithDerivative& T) const
  {
    return orbit_data(T)->position_cf_with_derivative();
  }

  //-----------------------------------------------------------------------
  /// Return velocity at given time. This is in m/s, in same coordinate
  /// system as position.
  //-----------------------------------------------------------------------

  virtual std::array<double, 3> velocity_ci(Time T) const
  {
    return orbit_data(std::move(T))->velocity_ci();
  }

  //-----------------------------------------------------------------------
  /// Minimum time that we can return OrbitData for.
  //-----------------------------------------------------------------------

  Time min_time() const { return min_tm; }

  //-----------------------------------------------------------------------
  /// Maximum time that we can return OrbitData for.
  //-----------------------------------------------------------------------

  Time max_time() const { return max_tm; }

  //-----------------------------------------------------------------------
  /// Return OrbitData for the given time. We should have min_time() <=
  /// T < max_time(). Note for orbit models that you do *not* need to
  /// include the derivative information for this version of orbit_data
  /// (which can be a great speed up). Users that want that information
  /// should call the TimeWithDerivative version.
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<OrbitData> orbit_data(Time T) const = 0;

  //-----------------------------------------------------------------------
  /// Return OrbitData for the given time. We should have min_time() <=
  /// T < max_time(). This version *should* include any AutoDerivative
  /// information if the orbit model has parameters.
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<OrbitData>
  orbit_data(const TimeWithDerivative& T) const = 0;
  virtual void print(std::ostream& Os) const { Os << "Orbit"; }
  static void interpolate(const std::array<double, 3>& P1,
                          const std::array<double, 3>& V1,
                          const std::array<double, 3>& P2,
                          const std::array<double, 3>& V2, double toffset,
                          double tspace, std::array<double, 3>& Pres,
                          std::array<double, 3>& Vres);
  static void interpolate(const std::array<AutoDerivative<double>, 3>& P1,
                          const std::array<AutoDerivative<double>, 3>& V1,
                          const std::array<AutoDerivative<double>, 3>& P2,
                          const std::array<AutoDerivative<double>, 3>& V2,
                          const AutoDerivative<double>& toffset, double tspace,
                          std::array<AutoDerivative<double>, 3>& Pres,
                          std::array<AutoDerivative<double>, 3>& Vres);
  static boost::math::quaternion<double>
  interpolate(const boost::math::quaternion<double>& Q1,
              const boost::math::quaternion<double>& Q2, double toffset,
              double tspace);
  static boost::math::quaternion<AutoDerivative<double>>
  interpolate(const boost::math::quaternion<AutoDerivative<double>>& Q1,
              const boost::math::quaternion<AutoDerivative<double>>& Q2,
              const AutoDerivative<double>& toffset, double tspace);

  //-----------------------------------------------------------------------
  /// This calculates the weighting factor to use to do a Lagrangian
  /// interpolation.
  //-----------------------------------------------------------------------

  template<class iterator>
  std::vector<double> static lagrangian_interpolation_factor(iterator tstart,
                                                             iterator tend,
                                                             const Time& t)
  {
    std::vector<double> res;
    for(iterator j = tstart; j != tend; ++j) {
      double tf = 1.0, bf = 1.0;
      for(iterator i = tstart; i != tend; ++i)
        if(i != j) {
          tf *= (t - *i);
          bf *= (*j - *i);
        }
      res.push_back(tf / bf);
    }
    return res;
  }

  template<class iterator>
  std::vector<AutoDerivative<double>> static lagrangian_interpolation_factor(
      iterator tstart, iterator tend, const TimeWithDerivative& t)
  {
    std::vector<AutoDerivative<double>> res;
    for(iterator j = tstart; j != tend; ++j) {
      AutoDerivative<double> tf = 1.0;
      double bf = 1.0;
      for(iterator i = tstart; i != tend; ++i)
        if(i != j) {
          tf *= (t - *i);
          bf *= (*j - *i);
        }
      res.push_back(tf / bf);
    }
    return res;
  }

  //-----------------------------------------------------------------------
  /// This calculates a Lagrangian interpolation of the given set of
  /// blitz::Array<double, 1> with the given time intervals.
  //-----------------------------------------------------------------------

  template<class iterator, class iterator2>
  static blitz::Array<double, 1>
  lagrangian_interpolation(iterator tstart, iterator tend, const Time& tm,
                           iterator2 vstart, iterator2 vend)
  {
    std::vector<double> fac = lagrangian_interpolation_factor(tstart, tend, tm);
    std::vector<double>::iterator ifac = fac.begin();
    blitz::Array<double, 1> res((*vstart).shape());
    res = 0.0;
    for(iterator2 v = vstart; v != vend && ifac != fac.end(); ++v, ++ifac)
      res += (*ifac) * (*v);
    return res;
  }

  template<class iterator, class iterator2>
  static blitz::Array<AutoDerivative<double>, 1>
  lagrangian_interpolation(iterator tstart, iterator tend,
                           const TimeWithDerivative& tm, iterator2 vstart,
                           iterator2 vend)
  {
    std::vector<AutoDerivative<double>> fac =
        lagrangian_interpolation_factor(tstart, tend, tm);
    std::vector<AutoDerivative<double>>::iterator ifac = fac.begin();
    blitz::Array<AutoDerivative<double>, 1> res((*vstart).shape());
    res = 0.0;
    for(iterator2 v = vstart; v != vend && ifac != fac.end(); ++v, ++ifac)
      res += (*ifac) * (*v);
    return res;
  }
protected:
  std::shared_ptr<OrbitData>
  orbit_data_time_derivative_from_velocity(const TimeWithDerivative& T) const;
  Time min_tm; ///< Minimum time that we have
  ///OrbitData for.
  Time max_tm; ///< Maximum time that we have
  ///OrbitData for.
  virtual void notify_update() { notify_update_do(*this); }
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a simple implementation of an Orbit. It just uses Kepler's
  equations. This is intended primarily for easy testing of other
  classes that need an Orbit, rather than being a realistic orbit
  simulation for real use.

  The default parameters are for a nominal MISR orbit.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class KeplerOrbit : public Orbit {
public:
  GEOCAL_THREAD_SAFE(KeplerOrbit)
  explicit KeplerOrbit(
      Time Min_time = Time::min_valid_time,
      Time Max_time = Time::max_valid_time,
      // This is 1998-06-30T10:51:28.32Z, w/o needing to do parsing.
      Time Epoch = Time::time_pgs(173357492.32),
      double Semimajor_axis = 7086930, double Eccentricity = 0.001281620,
      double Inclination = 98.199990, double Ra_ascending_node = 255.355971130,
      double Ap_at_epoch = 69.086962170,
      double Mean_anomaly_at_epoch = 290.912925280);
  std::shared_ptr<OrbitData> orbit_data(Time T) const override;
  std::shared_ptr<OrbitData>
  orbit_data(const TimeWithDerivative& T) const override;
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// Epoch that rest of data is for.
  //-----------------------------------------------------------------------

  const Time& epoch() const { return epoch_; }

  //-----------------------------------------------------------------------
  /// Set epoch that rest of data is for.
  //-----------------------------------------------------------------------

  void epoch(const Time& Epoch)
  {
    epoch_ = Epoch;
    notify_update();
  }

  //-----------------------------------------------------------------------
  /// Semimajor axis in meters.
  //-----------------------------------------------------------------------

  double semimajor_axis() const { return a_; }

  //-----------------------------------------------------------------------
  /// Set semimajor axis in meters
  //-----------------------------------------------------------------------

  void semimajor_axis(double Semimajor_axis)
  {
    a_ = Semimajor_axis;
    calc_freq_rev();
    notify_update();
  }

  //-----------------------------------------------------------------------
  /// Argument of perigee at epoch, in degrees.
  //-----------------------------------------------------------------------

  double argument_of_perigee() const { return ap_ * Constant::rad_to_deg; }

  //-----------------------------------------------------------------------
  /// Set Argument of perigee at epoch, in degrees.
  //-----------------------------------------------------------------------

  void argument_of_perigee(double Ap_at_epoch)
  {
    ap_ = Ap_at_epoch * Constant::deg_to_rad;
    notify_update();
  }

  //-----------------------------------------------------------------------
  /// Eccentricity of orbit.
  //-----------------------------------------------------------------------

  double eccentricity() const { return e_; }

  //-----------------------------------------------------------------------
  /// Set eccentricity of orbit.
  //-----------------------------------------------------------------------

  void eccentricity(double Eccentricity)
  {
    e_ = Eccentricity;
    notify_update();
  }

  //-----------------------------------------------------------------------
  /// Mean anomoly at epoch, in degrees.
  //-----------------------------------------------------------------------

  double mean_anomoly() const { return ma_ * Constant::rad_to_deg; }

  //-----------------------------------------------------------------------
  /// Set mean anomoly at epoch, in degrees.
  //-----------------------------------------------------------------------

  void mean_anomoly(double Mean_anomaly_at_epoch)
  {
    ma_ = Mean_anomaly_at_epoch * Constant::deg_to_rad;
    notify_update();
  }

  //-----------------------------------------------------------------------
  /// Inclination of orbit, in degrees.
  //-----------------------------------------------------------------------

  double inclination() const { return inc_ * Constant::rad_to_deg; }

  //-----------------------------------------------------------------------
  /// Set inclination of orbit, in degrees.
  //-----------------------------------------------------------------------

  void inclination(double Inclination)
  {
    inc_ = Inclination * Constant::deg_to_rad;
    calc_r();
    notify_update();
  }

  //-----------------------------------------------------------------------
  /// Right ascension of ascending node, in degrees.
  //-----------------------------------------------------------------------

  double right_ascension() const { return ra_ * Constant::rad_to_deg; }

  //-----------------------------------------------------------------------
  /// Set right ascension of ascending node, in degrees.
  //-----------------------------------------------------------------------

  void right_ascension(double Ra_ascending_node)
  {
    ra_ = Ra_ascending_node * Constant::deg_to_rad;
    calc_r();
    notify_update();
  }

  //-----------------------------------------------------------------------
  /// Period in seconds
  //-----------------------------------------------------------------------

  double period() const { return 2 * Constant::pi / freq_rev_; }
private:
  Time epoch_;        ///< Epoch that rest of data is for.
  double a_;          ///< Semimajor axis in meters.
  double ap_;         ///< Argument of perigee at epoch, in radians.
  double e_;          ///< Eccentricity of orbit.
  double freq_rev_{}; ///< 2 * pi / period of orbit. Called
  /// omega in Goldstein.
  double ma_; ///< Mean anomoly at epoch (in
  ///radians).
  double inc_; ///< Inclination of orbit, in radians.
  double ra_;  ///< Right ascension of ascending
  ///node, in radians.
  blitz::Array<double, 2> r_; ///< Rotation matrix that goes from
  /// orbit in xy plane to one with
  /// correct inclination and Right
  /// ascending node.
  void calc_freq_rev();
  void calc_r();
private:
  GEOCAL_SERIALIZABLE();
};

}

GEOCAL_EXPORT_KEY(QuaternionOrbitData);
GEOCAL_EXPORT_KEY(OrbitData);
GEOCAL_EXPORT_KEY(KeplerOrbit);
GEOCAL_EXPORT_KEY(Orbit);
