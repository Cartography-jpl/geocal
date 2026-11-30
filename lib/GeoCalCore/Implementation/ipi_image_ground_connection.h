#pragma once
#include "image_ground_connection.h"
#include "ipi.h"
#include "ostream_pad.h"
#include <blitz/array.h>
#include <memory>
#include <mutex>

namespace GeoCal {
namespace IpiImageGroundConnectionDetail {
//-----------------------------------------------------------------------
/// The spacecraft look vectors cf_look_vector_arr reuses, for one
/// number of subpixels: framelet line x sample x subpixel line x
/// subpixel sample. Read only once made. (Outside the class, like
/// IpiDetail::LastTime.)
//-----------------------------------------------------------------------

struct ScLookVectorCache {
  int nsubpixel_line = 0, nsubpixel_sample = 0;
  int band = 0;
  blitz::Array<ScLookVector, 4> sc_look_vector;
};
} // namespace IpiImageGroundConnectionDetail

/****************************************************************/ /**
  This is a ImageGroundConnection where the connection is made by a
  Ipi.

  Thread safety: the const functions can be called from several threads
  at once, if the Ipi (its orbit, camera, time table, refraction and
  velocity aberration), the DEM and the image allow it.
  cf_look_vector_arr shares one cache of spacecraft look vectors between
  the threads: it is made once for a number of subpixels and not changed
  after, and a call keeps the one it uses alive. initialize and loading
  from an archive need exclusive use, as does
  image_coordinate_jac_parm_fd (see ImageGroundConnection), and changing
  the camera while another thread uses it (the camera's rule).

  It observes its Ipi, and the Ipi's camera and orbit (following a
  camera or orbit the Ipi replaces), and passes their changes on to its
  own observers (see ImageGroundConnection). The Ipi's time table,
  refraction and velocity aberration aren't observed: replacing one
  through the Ipi is seen, a change in place isn't (call
  notify_change()).
*******************************************************************/

class IpiImageGroundConnection : public virtual ImageGroundConnection,
                                 public Observer<Camera>,
                                 public Observer<Ipi>,
                                 public Observer<Orbit> {
public:
  GEOCAL_THREAD_SAFE(IpiImageGroundConnection)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    ImageGroundConnection::thread_safety_members(Res);
    thread_safety_add(Res, ipi_);
  }
  //-----------------------------------------------------------------------
  // Constructor.
  //-----------------------------------------------------------------------

  IpiImageGroundConnection(const std::shared_ptr<Ipi>& I,
                           const std::shared_ptr<Dem>& D,
                           const std::shared_ptr<RasterImage>& Img,
                           const std::string& Title = "Image",
                           double Resolution = 30, double Max_height = 9000)
    : ImageGroundConnection(D, Img, std::shared_ptr<RasterImageMultiBand>(),
                            Title),
      ipi_(I), res(Resolution), max_h(Max_height)
  {
    observe_ipi();
  }

  //-----------------------------------------------------------------------
  /// Clear cache if camera changes.
  //-----------------------------------------------------------------------

  void notify_update([[maybe_unused]] const Camera& Observed_object) override
  {
    {
      std::scoped_lock lck(sc_look_vector_cache_mutex);
      sc_look_vector_cache.reset();
    }
    notify_change();
  }

  //-----------------------------------------------------------------------
  /// Our Ipi changed (a setter): observe its camera and orbit if they
  /// are new ones, and clear the cache (finding 142).
  //-----------------------------------------------------------------------

  void notify_update([[maybe_unused]] const Ipi& Observed_object) override
  {
    observe_camera();
    notify_change();
  }

  //-----------------------------------------------------------------------
  /// The Ipi's orbit changed: pass it on.
  //-----------------------------------------------------------------------

  void notify_update([[maybe_unused]] const Orbit& Observed_object) override
  {
    notify_change();
  }
  void cf_look_vector(const ImageCoordinate& Ic, CartesianFixedLookVector& Lv,
                      std::shared_ptr<CartesianFixed>& P) const override
  {
    // With the Ipi's velocity aberration and refraction, as
    // ground_coordinate uses them (see OrbitData::cf_look_vector_corrected)
    Time t;
    FrameCoordinate f;
    ipi_->time_table()->time(Ic, t, f);
    std::shared_ptr<OrbitData> od = ipi_->orbit()->orbit_data(t);
    Lv = od->cf_look_vector_corrected(
        ipi_->camera()->sc_look_vector(f, ipi_->band()), ipi_->refraction(),
        ipi_->velocity_aberration());
    P = od->position_cf();
  }
  blitz::Array<double, 7>
  cf_look_vector_arr(int ln_start, int smp_start, int nline, int nsamp,
                     int nsubpixel_line = 1, int nsubpixel_sample = 1,
                     int nintegration_step = 1) const override;
  blitz::Array<double, 1>
  collinearity_residual(const GroundCoordinate& Gc,
                        const ImageCoordinate& Ic_actual) const override;
  blitz::Array<double, 2> collinearity_residual_jacobian(
      const GroundCoordinate& Gc,
      const ImageCoordinate& Ic_actual) const override;
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_dem(const ImageCoordinate& Ic, const Dem& D) const override
  {
    Time t;
    FrameCoordinate f;
    ipi_->time_table()->time(Ic, t, f);
    if(t < ipi_->orbit()->min_time() || t >= ipi_->orbit()->max_time())
      throw ImageGroundConnectionFailed();
    return ipi_->orbit()->orbit_data(t)->surface_intersect(
        *ipi_->camera(), f, D, res, ipi_->band(), max_h, ipi_->refraction(),
        ipi_->velocity_aberration());
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_approx_height(const ImageCoordinate& Ic,
                                  double H) const override
  {
    Time t;
    FrameCoordinate f;
    ipi_->time_table()->time(Ic, t, f);
    if(t < ipi_->orbit()->min_time() || t >= ipi_->orbit()->max_time())
      throw ImageGroundConnectionFailed();
    return ipi_->orbit()
        ->orbit_data(t)
        ->reference_surface_intersect_approximate(
            *ipi_->camera(), f, ipi_->band(), H, ipi_->refraction(),
            ipi_->velocity_aberration());
  }
  ImageCoordinate image_coordinate(const GroundCoordinate& Gc) const override
  {
    ImageCoordinate result;
    bool success;
    ipi_->image_coordinate_extended(Gc, result, success);
    if(!success)
      throw ImageGroundConnectionFailed();
    return result;
  }
  blitz::Array<double, 2>
  image_coordinate_jac_parm(const GroundCoordinate& Gc) const override;
  void image_coordinate_with_status(const GroundCoordinate& Gc,
                                    ImageCoordinate& Res,
                                    bool& Success) const override
  {
    ipi_->image_coordinate_extended(Gc, Res, Success);
  }
  void image_coordinate_extended(const GroundCoordinate& Gc,
                                 ImageCoordinate& Res,
                                 bool& Success) const override
  {
    ipi_->image_coordinate_extended(Gc, Res, Success);
  }
  void print(std::ostream& Os) const override
  {
    OstreamPad opad(Os, "    ");
    Os << "IpiImageGroundConnection" << "\n"
       << "  Ipi: \n";
    opad << *ipi_;
    opad.strict_sync();
  }

  //-----------------------------------------------------------------------
  /// VelocityAberration object we are using. May be null if we are using
  /// the default first order approximation. Note that this gets
  /// forwarded to the Ipi object we are using - we just have this
  /// interface so we don't need to treat IpiImageGroundConnection
  /// differently then e.g., OrbitDataImageGroundConnection
  //-----------------------------------------------------------------------

  const std::shared_ptr<VelocityAberration>& velocity_aberration() const
  {
    return ipi_->velocity_aberration();
  }
  void velocity_aberration(const std::shared_ptr<VelocityAberration>& V)
  {
    ipi_->velocity_aberration(V);
  }

  //-----------------------------------------------------------------------
  /// Refraction that we are using. Note that this gets
  /// forwarded to the Ipi object we are using - we just have this
  /// interface so we don't need to treat IpiImageGroundConnection
  /// differently then e.g., OrbitDataImageGroundConnection.
  //-----------------------------------------------------------------------

  const std::shared_ptr<Refraction>& refraction() const
  {
    return ipi_->refraction();
  }
  void refraction(const std::shared_ptr<Refraction>& Ref)
  {
    ipi_->refraction(Ref);
  }

  //-----------------------------------------------------------------------
  /// IPI that we are using
  //-----------------------------------------------------------------------

  const std::shared_ptr<Ipi>& ipi() const { return ipi_; }

  //-----------------------------------------------------------------------
  /// Synonym of ipi, for backwards compatibility. This is deprecated,
  /// you should use the new ipi() name.
  //-----------------------------------------------------------------------

  const std::shared_ptr<Ipi>& ipi_ptr() const { return ipi_; }

  //-----------------------------------------------------------------------
  /// Resolution we step through Dem at, in meters.
  //-----------------------------------------------------------------------

  double resolution() const { return res; }

  void footprint_resolution(int Line, int Sample, double& Line_resolution_meter,
                            double& Sample_resolution_meter) const override;

  //-----------------------------------------------------------------------
  /// Maximum height we look through Dem at.
  //-----------------------------------------------------------------------

  double maximum_height() const { return max_h; }
  int number_line() const override
  {
    return ipi_->time_table()->max_line() + 1;
  }
  int number_sample() const override
  {
    return ipi_->camera()->number_sample(ipi_->band());
  }

  bool has_time() const override { return true; }
  Time pixel_time(const ImageCoordinate& Ic) const override
  {
    Time result;
    FrameCoordinate fc;
    ipi_->time_table()->time(Ic, result, fc);
    return result;
  }
protected:
  IpiImageGroundConnection() = default;
  void initialize(const std::shared_ptr<Ipi>& I, const std::shared_ptr<Dem>& D,
                  const std::shared_ptr<RasterImage>& Img,
                  const std::string& Title = "Image", double Resolution = 30,
                  double Max_height = 9000)
  {
    ImageGroundConnection::initialize(
        D, Img, std::shared_ptr<RasterImageMultiBand>(), Title);
    ipi_ = I;
    res = Resolution;
    max_h = Max_height;
    observe_ipi();
  }
private:
  void observe_ipi();
  void observe_camera();
  // The camera and orbit we observe: the Ipi's, unless they were
  // replaced since.
  std::weak_ptr<Camera> observed_camera_;
  std::weak_ptr<Orbit> observed_orbit_;
  std::shared_ptr<Ipi> ipi_;
  double res{}, max_h{};
  // Look vectors for cf_look_vector_arr, replaced (never changed) under
  // sc_look_vector_cache_mutex. Read the array only through the const
  // object: copying the blitz::Array handle would change its reference
  // count, which isn't atomic.
  mutable std::shared_ptr<
      const IpiImageGroundConnectionDetail::ScLookVectorCache>
      sc_look_vector_cache;
  mutable std::mutex sc_look_vector_cache_mutex;
  GEOCAL_SERIALIZABLE();
};

}

GEOCAL_EXPORT_KEY(IpiImageGroundConnection);
