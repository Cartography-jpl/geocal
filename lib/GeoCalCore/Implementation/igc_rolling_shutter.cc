#include "igc_rolling_shutter.h"
#include "ostream_pad.h"
#include "geocal_root.h"
#include "geocal_serialize_support.h"
#include <utility>
using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void IgcRollingShutter::save(Archive& ar,
                             [[maybe_unused]] const unsigned int version) const
{
  ar& GEOCAL_BASE_OBJECT_NVP(ImageGroundConnection);
  ar& GEOCAL_BASE_OBJECT_NVP(WithParameterNested);
  ar& GEOCAL_NVP_(orbit) & GEOCAL_NVP_(time_table) & GEOCAL_NVP(cam) &
      GEOCAL_NVP_(refraction) & GEOCAL_NVP_(roll_direction) & GEOCAL_NVP(res) &
      GEOCAL_NVP(b) & GEOCAL_NVP(max_h) & GEOCAL_NVP_(time_tolerance);
}

template<class Archive>
void IgcRollingShutter::load(Archive& ar,
                             [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(ImageGroundConnection);
  ar& GEOCAL_BASE_OBJECT_NVP(WithParameterNested);
  ar& GEOCAL_NVP_(orbit) & GEOCAL_NVP_(time_table) & GEOCAL_NVP(cam) &
      GEOCAL_NVP_(refraction) & GEOCAL_NVP_(roll_direction) & GEOCAL_NVP(res) &
      GEOCAL_NVP(b) & GEOCAL_NVP(max_h) & GEOCAL_NVP_(time_tolerance);
  observe_replace<Camera>(*this, observed_camera_, cam);
  orbit(orbit_);
}

GEOCAL_IMPLEMENT(IgcRollingShutter);
#endif

//-----------------------------------------------------------------------
/// Initialize object.
//-----------------------------------------------------------------------

void IgcRollingShutter::initialize(
    const std::shared_ptr<Orbit>& Orb,
    const std::shared_ptr<TimeTable>& Time_table,
    const std::shared_ptr<Camera>& Cam, const std::shared_ptr<Dem>& D,
    const std::shared_ptr<RasterImage>& Img, RollDirection Roll_direction,
    const std::string& Title, const std::shared_ptr<Refraction>& Ref,
    double Resolution, int Band, double Max_height)
{
  ImageGroundConnection::initialize(
      D, Img, std::shared_ptr<RasterImageMultiBand>(), Title);
  time_table_ = Time_table;
  cam = Cam;
  refraction_ = Ref;
  roll_direction_ = Roll_direction;
  res = Resolution;
  b = Band;
  max_h = Max_height;
  if(roll_direction_ != ROLL_LINE_DIRECTION)
    throw Exception("We currently only support roll line direction");

  calc_time_tolerance();
  observe_replace<Camera>(*this, observed_camera_, cam);
  orbit(Orb);
}

//-----------------------------------------------------------------------
/// Calculate the time tolerance we'll need when calculating the
/// image coordinate: 1e-4 of the time between the first 2 lines. This
/// is 1e-4 line, and in sample 1e-4 times the image motion per line
/// time (0.01 of a line was 0.2 pixel in sample for an image that
/// moves 20 pixels a line time, finding 40). The root finder converges
/// fast, so the smaller tolerance costs little.
//-----------------------------------------------------------------------

void IgcRollingShutter::calc_time_tolerance()
{
  Time t1, t2;
  FrameCoordinate fignore;
  time_table_->time(ImageCoordinate(0, 0), t1, fignore);
  time_table_->time(ImageCoordinate(1, 0), t2, fignore);
  time_tolerance_ = (t2 - t1) * 1e-4;
  // Make sure we don't get a ridiculous value due to some weirdness
  // in the time table.
  time_tolerance_ = std::max(time_tolerance_, 1e-10);
}

// See base class for description

void IgcRollingShutter::cf_look_vector(const ImageCoordinate& Ic,
                                       CartesianFixedLookVector& Lv,
                                       std::shared_ptr<CartesianFixed>& P) const
{
  Time t;
  FrameCoordinate f;
  time_table_->time(Ic, t, f);
  std::shared_ptr<QuaternionOrbitData> od = orbit_data(t);
  Lv = od->cf_look_vector(cam->sc_look_vector(f, b));
  P = position_cf(t);
}

// See base class for description

std::shared_ptr<GroundCoordinate>
IgcRollingShutter::ground_coordinate_dem(const ImageCoordinate& Ic,
                                         const Dem& D) const
{
  Time t;
  FrameCoordinate f;
  time_table_->time(Ic, t, f);
  return orbit_data(t)->surface_intersect(*cam, f, D, res, b, max_h);
}

blitz::Array<double, 1>
IgcRollingShutter::collinearity_residual(const GroundCoordinate& Gc,
                                         const ImageCoordinate& Ic_actual) const
{
  // Instead of the difference in ImageCoordinates returned by the
  // Ipi, use the difference in the FrameCoordinate for the time
  // associated with Ic_actual. This is faster to calculate, and the
  // Jacobian is much better behaved.
  Time t;
  FrameCoordinate fc_actual;
  time_table_->time(Ic_actual, t, fc_actual);
  FrameCoordinate fc_predict = orbit_data(t)->frame_coordinate(Gc, *cam, b);
  Array<double, 1> result(2);
  result(0) = fc_predict.line - fc_actual.line;
  result(1) = fc_predict.sample - fc_actual.sample;
  return result;
}

blitz::Array<double, 2> IgcRollingShutter::collinearity_residual_jacobian(
    const GroundCoordinate& Gc, const ImageCoordinate& Ic_actual) const
{
  TimeWithDerivative t;
  FrameCoordinateWithDerivative fc_actual;
  ImageCoordinateWithDerivative ica(Ic_actual.line, Ic_actual.sample);
  time_table_->time_with_derivative(ica, t, fc_actual);
  FrameCoordinateWithDerivative fc_predict =
      orbit_data(t)->frame_coordinate_with_derivative(Gc, *cam, b);
  Array<double, 2> result(2, fc_predict.line.number_variable() + 3);
  result(0, Range(0, result.cols() - 4)) =
      (fc_predict.line - fc_actual.line).gradient();
  result(1, Range(0, result.cols() - 4)) =
      (fc_predict.sample - fc_actual.sample).gradient();

  // Part of jacobian for cf coordinates.
  std::shared_ptr<OrbitData> od = orbit_data(t.value());
  std::shared_ptr<CartesianFixed> p1 = od->position_cf();
  std::shared_ptr<CartesianFixed> p2 = Gc.convert_to_cf();
  CartesianFixedLookVectorWithDerivative lv;
  for(int i = 0; i < 3; ++i) {
    AutoDerivative<double> p(p2->position[static_cast<std::size_t>(i)], i, 3);
    lv.look_vector[static_cast<std::size_t>(i)] =
        p - p1->position[static_cast<std::size_t>(i)];
  }
  ScLookVectorWithDerivative sl = od->sc_look_vector(lv);
  std::shared_ptr<Camera> c = cam;
  ArrayAd<double, 1> poriginal = c->parameter_with_derivative();
  c->parameter_with_derivative(c->parameter());
  FrameCoordinateWithDerivative fc_gc =
      cam->frame_coordinate_with_derivative(sl, b);
  c->parameter_with_derivative(poriginal);
  result(0, Range(result.cols() - 3, toEnd)) = fc_gc.line.gradient();
  result(1, Range(result.cols() - 3, toEnd)) = fc_gc.sample.gradient();
  return result;
}

// See base class for description

std::shared_ptr<GroundCoordinate>
IgcRollingShutter::ground_coordinate_approx_height(const ImageCoordinate& Ic,
                                                   double H) const
{
  Time t;
  FrameCoordinate f;
  time_table_->time(Ic, t, f);
  return orbit_data(t)->reference_surface_intersect_approximate(*cam, f, b, H);
}

namespace GeoCal::IgcRollingShutterHelper {
class IcEq : public GeoCal::DFunctorWithDerivative {
public:
  IcEq(const IgcRollingShutter& Igc, const std::shared_ptr<TimeTable>& Tt,
       const std::shared_ptr<Camera>& Cam,
       const std::shared_ptr<CartesianFixed>& P, Time Tmin, int Band)
    : igc(Igc), tt(Tt), cam(Cam), p(P), band(Band), tmin(std::move(Tmin))
  {
  }
  double operator()(const double& Toffset) const override
  {
    Time t = tmin + Toffset;
    FrameCoordinate fc(cam->frame_line_coordinate(sc_look_vector(t), band), 0);
    ImageCoordinate ic = tt->image_coordinate(t, fc);
    return ic.line - fc.line;
  }
  double df(double Toffset) const override
  {
    // Right now just do a finite difference. We can revisit this if
    // needed.
    double eps = 1e-3;
    // This might go past the edge of the time table, so add handling
    // to switch where eps is applied if needed.
    if(Toffset + eps < tt->max_time() - tmin)
      return ((*this)(Toffset + eps) - (*this)(Toffset)) / eps;
    else
      return ((*this)(Toffset) - (*this)(Toffset - eps)) / eps;
  }
  AutoDerivative<double> f_with_derivative(double Toffset) const override
  {
    Time t = tmin + Toffset;
    FrameCoordinateWithDerivative fc = cam->frame_coordinate_with_derivative(
        sc_look_vector_with_derivative(t), band);
    ImageCoordinateWithDerivative ic =
        tt->image_coordinate_with_derivative(t, fc);
    return ic.line - fc.line;
  }
  ImageCoordinate image_coordinate(double Toffset) const
  {
    Time t = tmin + Toffset;
    return tt->image_coordinate(t,
                                cam->frame_coordinate(sc_look_vector(t), band));
  }
  ImageCoordinateWithDerivative
  image_coordinate_with_derivative(const AutoDerivative<double>& Toffset) const
  {
    TimeWithDerivative t = TimeWithDerivative::time_pgs(tmin.pgs() + Toffset);
    return tt->image_coordinate_with_derivative(
        t, cam->frame_coordinate_with_derivative(
               sc_look_vector_with_derivative(t), band));
  }
  // Use the same interpolated orbit data as ground_coordinate does, so
  // image_coordinate is its inverse. (These used to take the attitude, and
  // for the derivative the position too, from the full orbit, so the round
  // trip was off by a fraction of a pixel.)
  ScLookVector sc_look_vector(const Time& T) const
  {
    std::shared_ptr<QuaternionOrbitData> od = orbit_data(T);
    return od->sc_look_vector(CartesianFixedLookVector(*od->position_cf(), *p));
  }
  ScLookVectorWithDerivative
  sc_look_vector_with_derivative(const TimeWithDerivative& T) const
  {
    std::shared_ptr<QuaternionOrbitData> od = igc.orbit_data(T);
    std::array<AutoDerivative<double>, 3> p2 =
        od->position_cf_with_derivative();
    CartesianFixedLookVectorWithDerivative lv;
    for(std::size_t i = 0; i < 3; ++i)
      lv.look_vector[i] = p->position[i] - p2[i];
    return od->sc_look_vector(lv);
  }
private:
  const IgcRollingShutter& igc;
  std::shared_ptr<QuaternionOrbitData> orbit_data(const Time& Tm) const
  {
    return igc.orbit_data(Tm);
  }
  std::shared_ptr<TimeTable> tt;
  std::shared_ptr<Camera> cam;
  std::shared_ptr<CartesianFixed> p;
  int band;
  Time tmin;
};
}

// See base class for description

ImageCoordinate
IgcRollingShutter::image_coordinate(const GroundCoordinate& Gc) const
{
  bool success;
  ImageCoordinate result;
  image_coordinate_with_status(Gc, result, success);
  if(!success)
    throw ImageGroundConnectionFailed();
  return result;
}

// See base class for description

void IgcRollingShutter::image_coordinate_with_status(const GroundCoordinate& Gc,
                                                     ImageCoordinate& Res,
                                                     bool& Success) const
{
  IgcRollingShutterHelper::IcEq eq(*this, time_table_, cam, Gc.convert_to_cf(),
                                   time_table_->min_time(), b);
  double t;
  if(!solve_time(eq, t)) {
    Success = false;
    return;
  }
  Res = eq.image_coordinate(t);
  Success = true;
}

//-----------------------------------------------------------------------
/// Solve for the time offset (from the time table's minimum) where the
/// ground point is seen. The bracket is inclusive: a root at either end
/// of the time table (the ground points of the first or last line,
/// where round off may put the root just outside) is found by a Newton
/// step from that end (finding 40: the bracket test failed there).
/// Returns false if the point isn't seen in the time table's range.
//-----------------------------------------------------------------------

bool IgcRollingShutter::solve_time(const IgcRollingShutterHelper::IcEq& Eq,
                                   double& T) const
{
  double tmax = time_table_->max_time() - time_table_->min_time();
  double e0 = Eq(0);
  double e1 = Eq(tmax);
  if(e0 * e1 <= 0) {
    T = root(Eq, 0, tmax, time_tolerance_);
    return true;
  }
  // Eq is in lines: a root within 0.01 line of an end
  const double end_tol = 0.01;
  double tend;
  double eend;
  if(std::fabs(e0) <= end_tol && std::fabs(e0) <= std::fabs(e1)) {
    tend = 0;
    eend = e0;
  } else if(std::fabs(e1) <= end_tol) {
    tend = tmax;
    eend = e1;
  } else
    return false;
  double d = Eq.df(tend);
  T = (d != 0 ? tend - eend / d : tend);
  T = std::min(std::max(T, 0.0), tmax);
  return true;
}

//-----------------------------------------------------------------------
/// solve_time with the derivative of the time.
//-----------------------------------------------------------------------

bool IgcRollingShutter::solve_time_with_derivative(
    const IgcRollingShutterHelper::IcEq& Eq, AutoDerivative<double>& T) const
{
  double tmax = time_table_->max_time() - time_table_->min_time();
  double e0 = Eq(0);
  double e1 = Eq(tmax);
  if(e0 * e1 <= 0) {
    T = root_with_derivative(Eq, 0, tmax, time_tolerance_);
    return true;
  }
  double tv;
  if(!solve_time(Eq, tv))
    return false;
  // A Newton step at the root gives its derivative (the implicit
  // function: dT = -dEq / Eq').
  AutoDerivative<double> f = Eq.f_with_derivative(tv);
  double d = Eq.df(tv);
  if(d == 0 || f.is_constant()) {
    T = tv;
    return true;
  }
  T = AutoDerivative<double>(tv, blitz::Array<double, 1>(-f.gradient() / d));
  return true;
}

// See base class for description

blitz::Array<double, 2>
IgcRollingShutter::image_coordinate_jac_parm(const GroundCoordinate& Gc) const
{
  IgcRollingShutterHelper::IcEq eq(*this, time_table_, cam, Gc.convert_to_cf(),
                                   time_table_->min_time(), b);
  AutoDerivative<double> t;
  if(!solve_time_with_derivative(eq, t))
    throw ImageGroundConnectionFailed();
  ImageCoordinateWithDerivative ic = eq.image_coordinate_with_derivative(t);
  Array<double, 2> jac(2, t.number_variable());
  if(t.number_variable() != 0) {
    if(!ic.line.is_constant())
      jac(0, Range::all()) = ic.line.gradient();
    else
      jac(0, Range::all()) = 0;
    if(!ic.sample.is_constant())
      jac(1, Range::all()) = ic.sample.gradient();
    else
      jac(1, Range::all()) = 0;
  }
  return jac;
}

// See base class for description

blitz::Array<double, 7> IgcRollingShutter::cf_look_vector_arr(
    int ln_start, int smp_start, int nline, int nsamp, int nsubpixel_line,
    int nsubpixel_sample, int nintegration_step) const
{
  CartesianFixedLookVector lv;
  blitz::Array<double, 7> result(nline, nsamp, nsubpixel_line, nsubpixel_sample,
                                 nintegration_step, 2, 3);
  for(int i = 0; i < nline; ++i) {
    Time t;
    FrameCoordinate f;
    time_table_->time(ImageCoordinate(i + ln_start, 0), t, f);
    std::vector<std::shared_ptr<OrbitData>> od;
    std::vector<std::shared_ptr<CartesianFixed>> pos;
    for(int k = 0; k < nintegration_step; ++k) {
      double tint = 0;
      if(k != 0)
        tint = cam->integration_time(b) / (nintegration_step - 1) * k;
      od.emplace_back(orbit_data(t + tint));
      pos.push_back(position_cf(t + tint));
    }
    double fline_space = 1.0 / nsubpixel_line;
    double fsamp_space = 1.0 / nsubpixel_sample;
    double fline_start = fline_space / 2.0 - 0.5;
    double fsamp_start = fsamp_space / 2.0 - 0.5;
    for(int j = 0; j < nsamp; ++j)
      for(int i2 = 0; i2 < nsubpixel_line; ++i2)
        for(int j2 = 0; j2 < nsubpixel_sample; ++j2) {
          FrameCoordinate fc(i + ln_start + fline_start + i2 * fline_space,
                             j + smp_start + fsamp_start + j2 * fsamp_space);
          ScLookVector slv = cam->sc_look_vector(fc, b);
          for(int k = 0; k < nintegration_step; ++k) {
            lv = od[static_cast<std::size_t>(k)]->cf_look_vector(slv);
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

// See base class for description

void IgcRollingShutter::footprint_resolution(
    int Line, int Sample, double& Line_resolution_meter,
    double& Sample_resolution_meter) const
{
  Time t;
  FrameCoordinate f;
  time_table_->time(ImageCoordinate(Line, Sample), t, f);
  // Go to edge of pixel
  f.line -= 0.5;
  f.sample -= 0.5;
  std::shared_ptr<GroundCoordinate> gc =
      orbit_data(t)->reference_surface_intersect_approximate(*cam, f, b);
  f.line += 1;
  std::shared_ptr<GroundCoordinate> gc1 =
      orbit_data(t)->reference_surface_intersect_approximate(*cam, f, b);
  f.line -= 1;
  f.sample += 1;
  std::shared_ptr<GroundCoordinate> gc2 =
      orbit_data(t)->reference_surface_intersect_approximate(*cam, f, b);
  Line_resolution_meter = distance(*gc, *gc1);
  Sample_resolution_meter = distance(*gc, *gc2);
}

// See base class for description
void IgcRollingShutter::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "IgcRollingShutter" << "\n"
     << "  Title:      " << title() << "\n"
     << "  Resolution: " << resolution() << "\n"
     << "  Band:       " << band() << "\n"
     << "  Max height: " << max_height() << "\n"
     << "  Orbit: \n";
  opad << *orbit_;
  opad.strict_sync();
  Os << "  Time table:\n";
  opad << *time_table_;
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
  opad.strict_sync();
}

//-----------------------------------------------------------------------
/// Set Camera that we are using
//-----------------------------------------------------------------------

void IgcRollingShutter::camera(const std::shared_ptr<Camera>& C)
{
  cam = C;
  observe_replace<Camera>(*this, observed_camera_, cam);
  clear_object();
  add_object(orbit_);
  add_object(cam);
  notify_change();
}

//-----------------------------------------------------------------------
/// Set orbit.
//-----------------------------------------------------------------------

void IgcRollingShutter::orbit(const std::shared_ptr<Orbit>& Orb)
{
  if(orbit_)
    orbit_->remove_observer(*this);
  orbit_ = Orb;
  orbit_->add_observer(*this);
  clear_object();
  add_object(orbit_);
  add_object(cam);
  notify_update(*orbit_);
}

// Called when orbit has changed.
void IgcRollingShutter::notify_update([[maybe_unused]] const Orbit& Orb)
{
  od1 = std::dynamic_pointer_cast<QuaternionOrbitData>(
      orbit_->orbit_data(TimeWithDerivative(time_table_->min_time())));
  od2 = std::dynamic_pointer_cast<QuaternionOrbitData>(
      orbit_->orbit_data(TimeWithDerivative(time_table_->max_time())));
  if(!od1 || !od2)
    throw Exception("This class only works with QuaternionOrbitData");
  pinterp = IgcRollingShutterHelper::PositionInterpolate(
      od1->position_cf()->position, od1->velocity_cf(),
      od2->position_cf()->position, od2->velocity_cf(), od1->time(),
      od2->time() - od1->time());
  qinterp = IgcRollingShutterHelper::QuaternionInterpolate(
      od1->sc_to_cf(), od2->sc_to_cf(), od1->time(), od2->time() - od1->time());
  notify_change();
}
