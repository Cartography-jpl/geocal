#include "ipi_image_ground_connection.h"
#include "geocal_serialize_support.h"
#include <cmath>

using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void IpiImageGroundConnection::serialize(
    Archive& ar, [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(ImageGroundConnection);
  ar& GEOCAL_NVP_(ipi) & GEOCAL_NVP(res) & GEOCAL_NVP(max_h);
  // Only on load: saving must not change the camera.
  if constexpr(Archive::is_loading::value)
    observe_ipi();
}

GEOCAL_IMPLEMENT(IpiImageGroundConnection);
#endif

//-----------------------------------------------------------------------
/// Observe our Ipi and its camera.
//-----------------------------------------------------------------------

void IpiImageGroundConnection::observe_ipi()
{
  ipi_->add_observer(*this);
  observe_camera();
}

//-----------------------------------------------------------------------
/// Observe the Ipi's camera (and stop observing one it replaced), and
/// clear the look vector cache.
//-----------------------------------------------------------------------

void IpiImageGroundConnection::observe_camera()
{
  std::shared_ptr<Camera> old = observed_camera_.lock();
  const std::shared_ptr<Camera>& cam = ipi_->camera();
  if(old != cam) {
    if(old)
      old->remove_observer(*this);
    if(cam)
      cam->add_observer(*this);
    observed_camera_ = cam;
  }
  std::scoped_lock lck(sc_look_vector_cache_mutex);
  sc_look_vector_cache.reset();
}

// See base class for description
void IpiImageGroundConnection::footprint_resolution(
    int Line, int Sample, double& Line_resolution_meter,
    double& Sample_resolution_meter) const
{
  Time t;
  FrameCoordinate f;
  ipi_->time_table()->time(ImageCoordinate(Line, Sample), t, f);
  // Go to edge of pixel
  f.line -= 0.5;
  f.sample -= 0.5;
  std::shared_ptr<GroundCoordinate> gc =
      ipi_->orbit()->orbit_data(t)->reference_surface_intersect_approximate(
          *ipi_->camera(), f, ipi_->band());
  f.line += 1;
  std::shared_ptr<GroundCoordinate> gc1 =
      ipi_->orbit()->orbit_data(t)->reference_surface_intersect_approximate(
          *ipi_->camera(), f, ipi_->band());
  f.line -= 1;
  f.sample += 1;
  std::shared_ptr<GroundCoordinate> gc2 =
      ipi_->orbit()->orbit_data(t)->reference_surface_intersect_approximate(
          *ipi_->camera(), f, ipi_->band());
  Line_resolution_meter = distance(*gc, *gc1);
  Sample_resolution_meter = distance(*gc, *gc2);
}

// See base class for description
blitz::Array<double, 7> IpiImageGroundConnection::cf_look_vector_arr(
    int ln_start, int smp_start, int nline, int nsamp, int nsubpixel_line,
    int nsubpixel_sample, int nintegration_step) const
{
  CartesianFixedLookVector lv;
  int nline_framelet = ipi_->camera()->number_line(ipi_->band());
  int nsamp_camera = ipi_->camera()->number_sample(ipi_->band());
  range_check(smp_start, 0, nsamp_camera);
  range_check_inclusive(nsamp, 0, nsamp_camera - smp_start);
  range_min_check(nsubpixel_line, 1);
  range_min_check(nsubpixel_sample, 1);
  range_min_check(nintegration_step, 1);
  blitz::Array<double, 7> result(nline, nsamp, nsubpixel_line, nsubpixel_sample,
                                 nintegration_step, 2, 3);
  // Much of the time, cf_look_vector_arr is called repeatedly with
  // the same number of subpixels, so the spacecraft look vectors are
  // kept and made again only when the number changes. The cache is
  // shared by all threads and never changed once stored: a thread
  // that needs another number makes a new one without the lock and
  // replaces it, and the shared_ptr keeps each alive while in use.
  // (Two threads may both make one; either is fine, they are the
  // same.)
  std::shared_ptr<const IpiImageGroundConnectionDetail::ScLookVectorCache>
      cache;
  {
    std::scoped_lock lck(sc_look_vector_cache_mutex);
    cache = sc_look_vector_cache;
  }
  if(!cache || cache->nsubpixel_line != nsubpixel_line ||
     cache->nsubpixel_sample != nsubpixel_sample ||
     cache->band != ipi_->band()) {
    auto c =
        std::make_shared<IpiImageGroundConnectionDetail::ScLookVectorCache>();
    c->nsubpixel_line = nsubpixel_line;
    c->nsubpixel_sample = nsubpixel_sample;
    c->band = ipi_->band();
    c->sc_look_vector.resize(nline_framelet, nsamp_camera, nsubpixel_line,
                             nsubpixel_sample);
    double fline_space = 1.0 / nsubpixel_line;
    double fsamp_space = 1.0 / nsubpixel_sample;
    double fline_start = fline_space / 2.0 - 0.5;
    double fsamp_start = fsamp_space / 2.0 - 0.5;
    for(int i = 0; i < nline_framelet; ++i)
      for(int j = 0; j < nsamp_camera; ++j)
        for(int i2 = 0; i2 < nsubpixel_line; ++i2)
          for(int j2 = 0; j2 < nsubpixel_sample; ++j2) {
            FrameCoordinate fc(i + fline_start + i2 * fline_space,
                               j + fsamp_start + j2 * fsamp_space);
            c->sc_look_vector(i, j, i2, j2) =
                ipi_->camera()->sc_look_vector(fc, ipi_->band());
          }
    cache = c;
    std::scoped_lock lck(sc_look_vector_cache_mutex);
    sc_look_vector_cache = cache;
  }
  const blitz::Array<ScLookVector, 4>& slv_arr = cache->sc_look_vector;

  const std::shared_ptr<Refraction>& ref = ipi_->refraction();
  const std::shared_ptr<VelocityAberration>& vabb = ipi_->velocity_aberration();
  double fline_space = 1.0 / nsubpixel_line;
  double fsamp_space = 1.0 / nsubpixel_sample;
  double fline_start = fline_space / 2.0 - 0.5;
  double fsamp_start = fsamp_space / 2.0 - 0.5;
  for(int i = 0; i < nline; ++i) {
    Time t;
    FrameCoordinate f;
    ipi_->time_table()->time(ImageCoordinate(i + ln_start, 0), t, f);
    // The frame line is the one the time table gives for this image
    // line (finding 141: this was i % nline_framelet, which is only right
    // when ln_start is a multiple of the framelet size). Where it isn't a
    // whole frame line the cached look vectors don't apply, and we
    // calculate them.
    int i_ind = static_cast<int>(std::lround(f.line));
    bool use_cache = (std::fabs(f.line - i_ind) < 1e-6 && i_ind >= 0 &&
                      i_ind < nline_framelet);
    std::vector<std::shared_ptr<OrbitData>> od;
    std::vector<std::shared_ptr<CartesianFixed>> pos;
    for(int k = 0; k < nintegration_step; ++k) {
      double tint = 0;
      if(k != 0)
        tint = ipi_->camera()->integration_time(ipi_->band()) /
               (nintegration_step - 1) * k;
      od.push_back(ipi_->orbit()->orbit_data(t + tint));
      pos.push_back(od[static_cast<std::size_t>(k)]->position_cf());
    }
    for(int j = 0; j < nsamp; ++j)
      for(int i2 = 0; i2 < nsubpixel_line; ++i2)
        for(int j2 = 0; j2 < nsubpixel_sample; ++j2) {
          ScLookVector slv_calc;
          if(!use_cache)
            slv_calc = ipi_->camera()->sc_look_vector(
                FrameCoordinate(f.line + fline_start + i2 * fline_space,
                                j + smp_start + fsamp_start + j2 * fsamp_space),
                ipi_->band());
          const ScLookVector& slv =
              use_cache ? slv_arr(i_ind, j + smp_start, i2, j2) : slv_calc;
          for(int k = 0; k < nintegration_step; ++k) {
            lv = od[static_cast<std::size_t>(k)]->cf_look_vector_corrected(
                slv, ref, vabb);
            for(int k2 = 0; k2 < 3; ++k2) {
              result(i, j, i2, j2, k, 0, k2) =
                  pos[static_cast<std::size_t>(k)]
                      ->position[static_cast<std::size_t>(k2)];
              result(i, j, i2, j2, k, 1, k2) =
                  lv.look_vector[static_cast<std::size_t>(k2)];
            }
          }
        }
  }
  return result;
}

blitz::Array<double, 2> IpiImageGroundConnection::image_coordinate_jac_parm(
    const GroundCoordinate& Gc) const
{
  ImageCoordinateWithDerivative ic;
  bool success;
  ipi_->image_coordinate_with_derivative_extended(Gc, ic, success);
  if(!success)
    throw ImageGroundConnectionFailed();
  Array<double, 2> result(
      2, std::max(ic.line.number_variable(), ic.sample.number_variable()));
  if(!ic.line.is_constant())
    result(0, Range::all()) = ic.line.gradient();
  else
    result(0, Range::all()) = 0;
  if(!ic.sample.is_constant())
    result(1, Range::all()) = ic.sample.gradient();
  else
    result(1, Range::all()) = 0;
  return result;
}

blitz::Array<double, 1> IpiImageGroundConnection::collinearity_residual(
    const GroundCoordinate& Gc, const ImageCoordinate& Ic_actual) const
{
  // Instead of the difference in ImageCoordinates returned by the
  // Ipi, use the difference in the FrameCoordinate for the time
  // associated with Ic_actual. This is faster to calculate, and the
  // Jacobian is much better behaved.
  Time t;
  FrameCoordinate fc_actual;
  ipi_->time_table()->time(Ic_actual, t, fc_actual);
  // With the refraction and velocity aberration image_coordinate (Ipi)
  // applies, so the residual is 0 where image_coordinate is exact
  // (Phase 10 finding 143).
  FrameCoordinate fc_predict = ipi_->orbit()->frame_coordinate(
      t, Gc, *ipi_->camera(), ipi_->band(), ipi_->refraction(),
      ipi_->velocity_aberration());
  Array<double, 1> result(2);
  result(0) = fc_predict.line - fc_actual.line;
  result(1) = fc_predict.sample - fc_actual.sample;
  return result;
}

blitz::Array<double, 2>
IpiImageGroundConnection::collinearity_residual_jacobian(
    const GroundCoordinate& Gc, const ImageCoordinate& Ic_actual) const
{
  TimeWithDerivative t;
  FrameCoordinateWithDerivative fc_actual;
  ImageCoordinateWithDerivative ica(Ic_actual.line, Ic_actual.sample);
  ipi_->time_table()->time_with_derivative(ica, t, fc_actual);
  const std::shared_ptr<Refraction>& ref = ipi_->refraction();
  const std::shared_ptr<VelocityAberration>& vabb = ipi_->velocity_aberration();
  FrameCoordinateWithDerivative fc_predict =
      ipi_->orbit()->frame_coordinate_with_derivative(t, Gc, *ipi_->camera(),
                                                      ipi_->band(), ref, vabb);
  Array<double, 2> result(2, fc_predict.line.number_variable() + 3);
  result(0, Range(0, result.cols() - 4)) =
      (fc_predict.line - fc_actual.line).gradient();
  result(1, Range(0, result.cols() - 4)) =
      (fc_predict.sample - fc_actual.sample).gradient();

  // Part of jacobian for cf coordinates.
  std::shared_ptr<OrbitData> od = ipi_->orbit()->orbit_data(t.value());
  if(ref || vabb) {
    // With refraction or velocity aberration, a central difference of
    // the residual with the corrections (Phase 10 finding 143): they
    // move the point the camera sees, so the look vector to Gc isn't
    // the one to differentiate. 1 m changes the frame coordinate
    // smoothly, and the second order error cancels.
    const double eps = 1.0;
    std::shared_ptr<CartesianFixed> gcf = Gc.convert_to_cf();
    const Camera& cam = *ipi_->camera();
    for(std::size_t i = 0; i < 3; ++i) {
      std::array<double, 3> pp = gcf->position, pm = gcf->position;
      pp[i] += eps;
      pm[i] -= eps;
      FrameCoordinate fp =
          od->frame_coordinate(*gcf->create(pp), cam, ipi_->band(), ref, vabb);
      FrameCoordinate fm =
          od->frame_coordinate(*gcf->create(pm), cam, ipi_->band(), ref, vabb);
      const int col = result.cols() - 3 + static_cast<int>(i);
      result(0, col) = (fp.line - fm.line) / (2 * eps);
      result(1, col) = (fp.sample - fm.sample) / (2 * eps);
    }
    return result;
  }
  std::shared_ptr<CartesianFixed> p1 = od->position_cf();
  std::shared_ptr<CartesianFixed> p2 = Gc.convert_to_cf();
  CartesianFixedLookVectorWithDerivative lv;
  for(int i = 0; i < 3; ++i) {
    AutoDerivative<double> p(p2->position[static_cast<std::size_t>(i)], i, 3);
    lv.look_vector[static_cast<std::size_t>(i)] =
        p - p1->position[static_cast<std::size_t>(i)];
  }
  ScLookVectorWithDerivative sl = od->sc_look_vector(lv);
  std::shared_ptr<Camera> c = ipi_->camera();
  ArrayAd<double, 1> poriginal = c->parameter_with_derivative();
  c->parameter_with_derivative(c->parameter());
  FrameCoordinateWithDerivative fc_gc =
      ipi_->camera()->frame_coordinate_with_derivative(sl, ipi_->band());
  c->parameter_with_derivative(poriginal);
  result(0, Range(result.cols() - 3, toEnd)) = fc_gc.line.gradient();
  result(1, Range(result.cols() - 3, toEnd)) = fc_gc.sample.gradient();
  return result;
}
