#pragma once
#include "image_ground_connection.h"
#include "orbit.h"
#include "refraction.h"
#include "velocity_aberration.h"
#include "simple_dem.h"
#include "ostream_pad.h"

namespace GeoCal {
/****************************************************************/ /**
  This is a ImageGroundConnection where the connection is made by
  OrbitData and a Camera.

  It observes its orbit (if made from one) and camera, and passes their
  changes on to its own observers (see ImageGroundConnection), as do its
  setters. The refraction and velocity aberration objects aren't
  observed: replacing one is seen, a change in place isn't (call
  notify_change()).

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class OrbitDataImageGroundConnection : public virtual ImageGroundConnection,
                                       public Observer<Orbit>,
                                       public Observer<Camera> {
public:
  GEOCAL_THREAD_SAFE(OrbitDataImageGroundConnection)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    ImageGroundConnection::thread_safety_members(Res);
    // The const functions don't use orb (only notify_update does, to
    // remake od), but it is listed so the rule stays simple.
    thread_safety_add(Res, orb);
    thread_safety_add(Res, od);
    thread_safety_add(Res, cam);
    thread_safety_add(Res, refraction_);
    thread_safety_add(Res, velocity_aberration_);
  }
  //-----------------------------------------------------------------------
  /// Constructor. You can optionally include a approximate refraction
  /// correction, the default is not to.
  //-----------------------------------------------------------------------

  OrbitDataImageGroundConnection(
      const std::shared_ptr<OrbitData>& Od, const std::shared_ptr<Camera>& Cam,
      const std::shared_ptr<Dem>& D, const std::shared_ptr<RasterImage>& Img,
      const std::string& Title = "",
      const std::shared_ptr<Refraction>& Ref = std::shared_ptr<Refraction>(),
      const std::shared_ptr<VelocityAberration>& Vabb =
          std::shared_ptr<VelocityAberration>(),
      double Resolution = 30, int Band = 0, double Max_height = 9000)
    : ImageGroundConnection(D, Img, std::shared_ptr<RasterImageMultiBand>(),
                            Title),
      od(Od), cam(Cam), refraction_(Ref), velocity_aberration_(Vabb),
      res(Resolution), b(Band), max_h(Max_height)
  {
    observe_replace<Camera>(*this, observed_camera_, cam);
  }

  //-----------------------------------------------------------------------
  /// Constructor that takes an Orbit and a time. We populate this using
  /// the OrbitData from the orbit for that time. Moreover, we make this
  /// class an Observer of the underlying orbit. When the orbit
  /// notifies us of changes, we regenerate the orbit data. This means
  /// that this class will remain in sync with changes in the underlying
  /// orbit.
  //-----------------------------------------------------------------------

  OrbitDataImageGroundConnection(
      const std::shared_ptr<Orbit>& Orb, const Time& Tm,
      const std::shared_ptr<Camera>& Cam, const std::shared_ptr<Dem>& D,
      const std::shared_ptr<RasterImage>& Img, const std::string& Title = "",
      const std::shared_ptr<Refraction>& Ref = std::shared_ptr<Refraction>(),
      const std::shared_ptr<VelocityAberration>& Vabb =
          std::shared_ptr<VelocityAberration>(),
      double Resolution = 30, int Band = 0, double Max_height = 9000)
    : ImageGroundConnection(D, Img, std::shared_ptr<RasterImageMultiBand>(),
                            Title),
      orb(Orb), cam(Cam), refraction_(Ref), velocity_aberration_(Vabb),
      res(Resolution), b(Band), max_h(Max_height)
  {
    od = orb->orbit_data(TimeWithDerivative(Tm));
    orb->add_observer(*this);
    observe_replace<Camera>(*this, observed_camera_, cam);
  }
  void notify_update(const Orbit& Orb) override
  {
    od = Orb.orbit_data(od->time_with_derivative());
    notify_change();
  }

  //-----------------------------------------------------------------------
  /// Our camera changed: pass it on.
  //-----------------------------------------------------------------------

  void notify_update([[maybe_unused]] const Camera& Observed_object) override
  {
    notify_change();
  }
  blitz::Array<double, 7>
  cf_look_vector_arr([[maybe_unused]] int ln_start,
                     [[maybe_unused]] int smp_start, [[maybe_unused]] int nline,
                     [[maybe_unused]] int nsamp,
                     [[maybe_unused]] int nsubpixel_line = 1,
                     [[maybe_unused]] int nsubpixel_sample = 1,
                     [[maybe_unused]] int nintegration_step = 1) const override
  {
    throw Exception("Need to implement this.\n");
  }
  void cf_look_vector(const ImageCoordinate& Ic, CartesianFixedLookVector& Lv,
                      std::shared_ptr<CartesianFixed>& P) const override
  {
    // With our velocity aberration and refraction, as ground_coordinate
    // uses them (see OrbitData::cf_look_vector_corrected)
    Lv = od->cf_look_vector_corrected(
        cam->sc_look_vector(FrameCoordinate(Ic.line, Ic.sample), b),
        refraction_, velocity_aberration_);
    P = od->position_cf();
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_dem(const ImageCoordinate& Ic, const Dem& D) const override
  {
    return od->surface_intersect(*cam, FrameCoordinate(Ic.line, Ic.sample), D,
                                 res, b, max_h, refraction_,
                                 velocity_aberration_);
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_approx_height(const ImageCoordinate& Ic,
                                  double H) const override
  {
    return od->reference_surface_intersect_approximate(
        *cam, FrameCoordinate(Ic.line, Ic.sample), b, H, refraction_,
        velocity_aberration_);
  }
  ImageCoordinate image_coordinate(const GroundCoordinate& Gc) const override
  {
    FrameCoordinate fc =
        od->frame_coordinate(Gc, *cam, b, refraction_, velocity_aberration_);
    return ImageCoordinate(fc.line, fc.sample);
  }

  //-----------------------------------------------------------------------
  /// Return the Jacobian of the image coordinates with respect to the
  /// parameters.
  //-----------------------------------------------------------------------

  blitz::Array<double, 2>
  image_coordinate_jac_parm(const GroundCoordinate& Gc) const override
  {
    FrameCoordinateWithDerivative fc = od->frame_coordinate_with_derivative(
        Gc, *cam, b, refraction_, velocity_aberration_);
    blitz::Array<double, 2> result(2, fc.line.gradient().rows());
    // Slicing an empty dimension (no parameters) is an error in a Blitz
    // debug build.
    if(result.cols() > 0) {
      result(0, blitz::Range::all()) = fc.line.gradient();
      result(1, blitz::Range::all()) = fc.sample.gradient();
    }
    return result;
  }

  //-----------------------------------------------------------------------
  /// This is image_coordinate, but include the derivative of this
  /// with respect to the parameters of the Camera and OrbitData. Not
  /// sure if we want this to be a general ImageGroundConnection
  /// function, but for now we have this defined just for this class.
  //-----------------------------------------------------------------------

  virtual ImageCoordinateWithDerivative
  image_coordinate_with_derivative(const GroundCoordinate& Gc) const
  {
    FrameCoordinateWithDerivative fc = od->frame_coordinate_with_derivative(
        Gc, *cam, b, refraction_, velocity_aberration_);
    return ImageCoordinateWithDerivative(fc.line, fc.sample);
  }
  void print(std::ostream& Os) const override
  {
    OstreamPad opad(Os, "    ");
    Os << "OrbitDataImageGroundConnection" << "\n"
       << "  Title:      " << title() << "\n"
       << "  Resolution: " << resolution() << "\n"
       << "  Band:       " << band() << "\n"
       << "  Max height: " << max_height() << "\n"
       << "  Orbit Data: \n";
    opad << *od;
    opad.strict_sync();
    Os << "  Camera: \n";
    opad << *cam;
    opad.strict_sync();
    Os << "  Dem: \n";
    opad << dem();
    opad.strict_sync();
    Os << "  Image: \n";
    if(!image())
      opad << "No image\n";
    else
      opad << *image();
    opad.strict_sync();
    Os << "  Refraction\n";
    if(!refraction())
      opad << "No refraction model included\n";
    else
      opad << *refraction();
    Os << "  VelocityAberration\n";
    if(!velocity_aberration())
      opad << "No velocity_aberration model included, using first order "
              "approximation\n";
    else
      opad << *velocity_aberration();
    opad.strict_sync();
  }

  //-----------------------------------------------------------------------
  /// Orbit data that we are using
  //-----------------------------------------------------------------------

  const std::shared_ptr<OrbitData>& orbit_data() const { return od; }

  //-----------------------------------------------------------------------
  /// Orbit that we are using, may be null if we are just using a fixed
  /// orbit data.
  //-----------------------------------------------------------------------

  const std::shared_ptr<Orbit>& orbit() const { return orb; }

  //-----------------------------------------------------------------------
  /// Set orbit data that we are using
  //-----------------------------------------------------------------------

  void orbit_data(const std::shared_ptr<OrbitData>& Od)
  {
    od = Od;
    notify_change();
  }

  bool has_time() const override { return true; }
  Time pixel_time([[maybe_unused]] const ImageCoordinate& Ic) const override
  {
    return od->time();
  }

  //-----------------------------------------------------------------------
  /// Camera that we are using
  //-----------------------------------------------------------------------

  const std::shared_ptr<Camera>& camera() const { return cam; }

  //-----------------------------------------------------------------------
  /// Set Camera that we are using
  //-----------------------------------------------------------------------

  void camera(const std::shared_ptr<Camera>& C)
  {
    cam = C;
    observe_replace<Camera>(*this, observed_camera_, cam);
    notify_change();
  }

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
  /// VelocityAberration object we are using. May be null if we are using
  /// the default first order approximation.
  //-----------------------------------------------------------------------
  std::shared_ptr<VelocityAberration> velocity_aberration() const
  {
    return velocity_aberration_;
  }

  //-----------------------------------------------------------------------
  /// Set the VelocityAberration object we are using. May be null if we are using
  /// the default first order approximation.
  //-----------------------------------------------------------------------
  void velocity_aberration(const std::shared_ptr<VelocityAberration>& Vabb)
  {
    velocity_aberration_ = Vabb;
    notify_change();
  }

  int number_line() const override { return cam->number_line(band()); }
  int number_sample() const override { return cam->number_sample(band()); }
protected:
  OrbitDataImageGroundConnection() = default;
private:
  std::shared_ptr<Orbit> orb;
  std::shared_ptr<OrbitData> od;
  std::shared_ptr<Camera> cam;
  std::shared_ptr<Refraction> refraction_;
  std::shared_ptr<VelocityAberration> velocity_aberration_;
  // The camera we observe (cam, unless it was replaced since).
  std::weak_ptr<Camera> observed_camera_;
  double res{};
  int b{};
  double max_h{};
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(OrbitDataImageGroundConnection);
GEOCAL_CLASS_VERSION(OrbitDataImageGroundConnection, 1)
