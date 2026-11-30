#pragma once
#include "image_ground_connection.h"
#include "orbit.h"
#include "time_table.h"
#include "refraction.h"
#include "camera.h"
#include <utility>

namespace GeoCal {
namespace IgcRollingShutterHelper {
class IcEq; // Internally used class. We need to
// declare this because we need to
// make it a friend class.
// Helper class that does a fast interpolation of position. See
// interpolation of position in orbit.cc, this just caches some
// of the intermediate values to we can rapidly calculate position
// at different times.
class PositionInterpolate {
public:
  PositionInterpolate() = default;
  PositionInterpolate(const std::array<double, 3>& P1,
                      const std::array<double, 3>& V1,
                      const std::array<double, 3>& P2,
                      const std::array<double, 3>& V2, Time Tmin, double Tspace)
    : tmin(std::move(Tmin)), tspace(Tspace)
  {
    for(std::size_t i = 0; i < 3; ++i) {
      c0[i] = P1[i];
      c1[i] = V1[i] * tspace;
      c2[i] = (P2[i] - P1[i]) * 3 - (V2[i] + V1[i] * 2) * tspace;
      c3[i] = (P2[i] - P1[i]) * (-2) + (V2[i] + V1[i]) * tspace;
    }
  }
  void position(const Time& T, std::array<double, 3>& Pres) const
  {
    double t = (T - tmin) / tspace;
    for(std::size_t i = 0; i < 3; ++i)
      Pres[i] = c0[i] + (c1[i] + (c2[i] + c3[i] * t) * t) * t;
  }
  void velocity(const Time& T, std::array<double, 3>& Vres) const
  {
    double t = (T - tmin) / tspace;
    for(std::size_t i = 0; i < 3; ++i)
      Vres[i] = (c1[i] + (c2[i] * 2 + c3[i] * (3 * t)) * t) / tspace;
  }
private:
  std::array<double, 3> c0{}, c1{}, c2{}, c3{};
  Time tmin;
  double tspace{};
};
// Helper class that does a fast interpolation of quaternion rotations
class QuaternionInterpolate {
public:
  QuaternionInterpolate() = default;
  QuaternionInterpolate(const boost::math::quaternion<double>& Q1,
                        const boost::math::quaternion<double>& Q2, Time Tmin,
                        double Tspace)
    : q1(Q1), q2(Q2), tmin(std::move(Tmin)), tspace(Tspace)
  {
  }
  boost::math::quaternion<double> operator()(const Time& Tm) const
  {
    return interpolate_quaternion_rotation(q1, q2, Tm - tmin, tspace);
  }
private:
  boost::math::quaternion<double> q1, q2;
  Time tmin;
  double tspace{};
};
}

/****************************************************************/ /**
  This is a ImageGroundConnection where the connection is made by
  OrbitData and a Camera. This is similar to
  OrbitDataImageGroundConnection, however this is intended for use
  with a rolling shutter camera. 

  A rolling shutter is common with CMOS sensors. Rather than 
  recording an image at a single instance, the image is recorded by
  scanning over the camera rapidly in either the line or sample
  direction.

  If the camera is moving while the image is taken (e.g., it is on an
  aircraft), then significant differences can occur between modeling
  this as close a frame camera vs. modeling the rolling shutter.

  We currently only support the line roll direction, although we 
  have some interface support for sample roll direction (just in case 
  we need to expand this in the future).

  Note that this class assumes that the orbit data varies smoothly 
  over the time that the rolling shutter operates. We speed up the
  class by taking the orbit data at the start and end of the rolling
  shutter and interpolating. If this is *not* true of the orbit data,
  then there will be significant errors in the calculations done by
  this class.

  It observes its orbit and camera, and passes their changes on to its
  own observers (see ImageGroundConnection), as do its setters. The
  time table and refraction objects aren't observed: replacing one is
  seen, a change in place isn't (call notify_change()).
*******************************************************************/

class IgcRollingShutter : public virtual ImageGroundConnection,
                          public virtual WithParameterNested,
                          public Observer<Orbit>,
                          public Observer<Camera> {
public:
  enum RollDirection { ROLL_LINE_DIRECTION, ROLL_SAMPLE_DIRECTION };

  //-----------------------------------------------------------------------
  /// Constructor that takes a Orbit and a Time_table. If the roll
  /// direction is in the line direction we assume that all the samples
  /// for a particular line are acquired at the same time, and if the
  /// roll direction is in the sample direction we assume that all the
  /// lines for a particular sample are acquired at the same time.
  ///
  /// You can optionally include a approximate refraction
  /// correction, the default is not to.
  ///
  /// NOTE: refraction doesn't seem to actually be used. I think this
  /// was something we started to add, but didn't actually complete. We
  /// can come back to this. Usually the effect of refraction is pretty small.
  //-----------------------------------------------------------------------

  IgcRollingShutter(
      const std::shared_ptr<Orbit>& Orb,
      const std::shared_ptr<TimeTable>& Time_table,
      const std::shared_ptr<Camera>& Cam, const std::shared_ptr<Dem>& D,
      const std::shared_ptr<RasterImage>& Img,
      RollDirection Roll_direction = ROLL_LINE_DIRECTION,
      const std::string& Title = "",
      const std::shared_ptr<Refraction>& Ref = std::shared_ptr<Refraction>(),
      double Resolution = 30, int Band = 0, double Max_height = 9000)
  {
    initialize(Orb, Time_table, Cam, D, Img, Roll_direction, Title, Ref,
               Resolution, Band, Max_height);
  }

  void notify_update(const Orbit& Orb) override;

  //-----------------------------------------------------------------------
  /// Our camera changed: pass it on.
  //-----------------------------------------------------------------------

  void notify_update([[maybe_unused]] const Camera& Observed_object) override
  {
    notify_change();
  }

  void cf_look_vector(const ImageCoordinate& Ic, CartesianFixedLookVector& Lv,
                      std::shared_ptr<CartesianFixed>& P) const override;
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_dem(const ImageCoordinate& Ic, const Dem& D) const override;
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_approx_height(const ImageCoordinate& Ic,
                                  double H) const override;
  ImageCoordinate image_coordinate(const GroundCoordinate& Gc) const override;
  void image_coordinate_with_status(const GroundCoordinate& Gc,
                                    ImageCoordinate& Res,
                                    bool& Success) const override;
  blitz::Array<double, 2>
  image_coordinate_jac_parm(const GroundCoordinate& Gc) const override;
  blitz::Array<double, 1>
  collinearity_residual(const GroundCoordinate& Gc,
                        const ImageCoordinate& Ic_actual) const override;
  blitz::Array<double, 2> collinearity_residual_jacobian(
      const GroundCoordinate& Gc,
      const ImageCoordinate& Ic_actual) const override;
  blitz::Array<double, 7>
  cf_look_vector_arr(int ln_start, int smp_start, int nline, int nsamp,
                     int nsubpixel_line = 1, int nsubpixel_sample = 1,
                     int nintegration_step = 1) const override;
  void footprint_resolution(int Line, int Sample, double& Line_resolution_meter,
                            double& Sample_resolution_meter) const override;
  bool has_time() const override { return true; }
  Time pixel_time(const ImageCoordinate& Ic) const override
  {
    Time t;
    FrameCoordinate fc;
    time_table_->time(Ic, t, fc);
    return t;
  }
  void print(std::ostream& Os) const override;

  int number_line() const override { return cam->number_line(0); }
  int number_sample() const override { return cam->number_sample(0); }
  int number_band() const override { return cam->number_band(); }

  //-----------------------------------------------------------------------
  /// Orbit that we are using
  //-----------------------------------------------------------------------

  const std::shared_ptr<Orbit>& orbit() const { return orbit_; }
  void orbit(const std::shared_ptr<Orbit>& Orb);

  //-----------------------------------------------------------------------
  /// Time table that we are using
  //-----------------------------------------------------------------------

  const std::shared_ptr<TimeTable>& time_table() const { return time_table_; }

  //-----------------------------------------------------------------------
  /// Set time table.
  //-----------------------------------------------------------------------

  void time_table(const std::shared_ptr<TimeTable>& Tt)
  {
    time_table_ = Tt;
    // The tolerance comes from the time table's line spacing (finding
    // 172: it kept the old table's)
    calc_time_tolerance();
    notify_update(*orbit_);
  }

  //-----------------------------------------------------------------------
  /// Camera that we are using
  //-----------------------------------------------------------------------

  const std::shared_ptr<Camera>& camera() const { return cam; }
  void camera(const std::shared_ptr<Camera>& C);

  //-----------------------------------------------------------------------
  /// Resolution in meters that we examine Dem out. This affects how
  /// long ground_coordinate takes to figure out. It should be about the
  /// resolution of the Dem
  //-----------------------------------------------------------------------

  double resolution() const { return res; }

  //-----------------------------------------------------------------------
  /// Set resolution in meters that we examine Dem out. This affects how
  /// long ground_coordinate takes to figure out. It should be about the
  /// resolution of the Dem
  //-----------------------------------------------------------------------

  void resolution(double R)
  {
    res = R;
    notify_change();
  }

  //-----------------------------------------------------------------------
  /// Camera band we are using.
  //-----------------------------------------------------------------------

  int band() const { return b; }

  //-----------------------------------------------------------------------
  /// Set camera band we are using.
  //-----------------------------------------------------------------------

  void band(int B)
  {
    b = B;
    notify_change();
  }

  //-----------------------------------------------------------------------
  /// Maximum height that we expect to see in the Dem.
  //-----------------------------------------------------------------------

  double max_height() const { return max_h; }

  //-----------------------------------------------------------------------
  /// Set Maximum height that we expect to see in the Dem.
  //-----------------------------------------------------------------------

  void max_height(double Max_h)
  {
    max_h = Max_h;
    notify_change();
  }

  //-----------------------------------------------------------------------
  /// Refraction object we are using. May be null if we aren't including
  /// refraction.
  //-----------------------------------------------------------------------

  std::shared_ptr<Refraction> refraction() const { return refraction_; }

  //-----------------------------------------------------------------------
  /// Set refraction object we are using. May be null if we aren't including
  /// refraction.
  //-----------------------------------------------------------------------

  void refraction(const std::shared_ptr<Refraction>& Ref)
  {
    refraction_ = Ref;
    notify_change();
  }

  //-----------------------------------------------------------------------
  /// Roll direction that rolling shutter moves.
  //-----------------------------------------------------------------------

  RollDirection roll_direction() const { return roll_direction_; }

  blitz::Array<double, 1> parameter() const override
  {
    return WithParameterNested::parameter();
  }
  void parameter(const blitz::Array<double, 1>& Parm) override
  {
    WithParameterNested::parameter(Parm);
  }
  ArrayAd<double, 1> parameter_with_derivative() const override
  {
    return WithParameterNested::parameter_with_derivative();
  }
  void parameter_with_derivative(const ArrayAd<double, 1>& Parm) override
  {
    WithParameterNested::parameter_with_derivative(Parm);
  }
protected:
  //-----------------------------------------------------------------------
  /// Default constructor. Derived classes should make sure to call init.
  //-----------------------------------------------------------------------

  IgcRollingShutter() = default;

  void initialize(
      const std::shared_ptr<Orbit>& Orb,
      const std::shared_ptr<TimeTable>& Time_table,
      const std::shared_ptr<Camera>& Cam, const std::shared_ptr<Dem>& D,
      const std::shared_ptr<RasterImage>& Img,
      RollDirection Roll_direction = ROLL_LINE_DIRECTION,
      const std::string& Title = "",
      const std::shared_ptr<Refraction>& Ref = std::shared_ptr<Refraction>(),
      double Resolution = 30, int Band = 0, double Max_height = 9000);
private:
  friend class IgcRollingShutterHelper::IcEq;
  std::shared_ptr<Orbit> orbit_;
  std::shared_ptr<QuaternionOrbitData> od1;
  std::shared_ptr<QuaternionOrbitData> od2;
  IgcRollingShutterHelper::PositionInterpolate pinterp;
  IgcRollingShutterHelper::QuaternionInterpolate qinterp;
  void position_cf(const Time& Tm, std::array<double, 3>& Pres) const
  {
    pinterp.position(Tm, Pres);
  }
  std::shared_ptr<CartesianFixed> position_cf(const Time& Tm) const
  {
    std::array<double, 3> p{};
    position_cf(Tm, p);
    return od1->position_cf()->create(p);
  }
  boost::math::quaternion<double> velocity_cf(const Time& Tm) const
  {
    std::array<double, 3> v{};
    pinterp.velocity(Tm, v);
    return boost::math::quaternion<double>(0, v[0], v[1], v[2]);
  }
  boost::math::quaternion<double> sc_to_cf(const Time& Tm) const
  {
    return qinterp(Tm);
  }
  std::shared_ptr<QuaternionOrbitData> orbit_data(const Time& Tm) const
  {
    return QuaternionOrbitData::interpolate(*od1, *od2, Tm);
  }
  std::shared_ptr<QuaternionOrbitData>
  orbit_data(const TimeWithDerivative& Tm) const
  {
    return QuaternionOrbitData::interpolate(*od1, *od2, Tm);
  }
  std::shared_ptr<TimeTable> time_table_;
  std::shared_ptr<Camera> cam;
  // The camera we observe (cam, unless it was replaced since).
  std::weak_ptr<Camera> observed_camera_;
  std::shared_ptr<Refraction> refraction_;
  RollDirection roll_direction_ = ROLL_LINE_DIRECTION;
  double res{};
  int b{};
  double max_h{};
  double time_tolerance_{};
  void calc_time_tolerance();
  bool solve_time(const IgcRollingShutterHelper::IcEq& Eq, double& T) const;
  bool solve_time_with_derivative(const IgcRollingShutterHelper::IcEq& Eq,
                                  AutoDerivative<double>& T) const;
  GEOCAL_SERIALIZABLE_SPLIT();
};
}

GEOCAL_EXPORT_KEY(IgcRollingShutter);
