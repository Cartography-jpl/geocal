#include "image_ground_connection.h"
#include <optional>
#include <algorithm>
#include <memory>
#include "simple_dem.h"
#include "ostream_pad.h"
#include "geocal_serialize_support.h"
using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void ImageGroundConnection::serialize(Archive& ar, const unsigned int version)
{
  GEOCAL_GENERIC_BASE(WithParameter);
  GEOCAL_BASE(ImageGroundConnection, WithParameter);
  ar& GEOCAL_NVP_(dem) & GEOCAL_NVP_(image) & GEOCAL_NVP_(image_mb) &
      GEOCAL_NVP_(title) & GEOCAL_NVP_(image_mask) & GEOCAL_NVP_(ground_mask);
  // Version 1: the GLAS/GFM ids (finding 54). Version 0 has none.
  if(version > 0)
    ar& GEOCAL_NVP_(platform_id) & GEOCAL_NVP_(payload_id) &
        GEOCAL_NVP_(sensor_id);
  // Version 2: the GLAS/GFM dynamic range and covariance (P16 S26)
  if(version > 1)
    ar& GEOCAL_NVP_(dynamic_range) & GEOCAL_NVP_(glas_gfm_covariance_des);
}

template<class Archive>
void OffsetImageGroundConnection::serialize(Archive& ar,
                                            const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(ImageGroundConnection);
  ar& GEOCAL_NVP2("original_image_ground_connection", ig_) &
      GEOCAL_NVP_(line_offset) & GEOCAL_NVP_(sample_offset);
  // Version 1 has the size of a subset (P16 S8); version 0 is the
  // original's (-1)
  if(version > 0)
    ar& GEOCAL_NVP_(number_line) & GEOCAL_NVP_(number_sample);
  // Observers aren't saved: observe the original again after a load.
  if constexpr(Archive::is_loading::value)
    ig_->add_observer(*this);
}

template<class Archive>
void ImageGroundConnectionCopy::serialize(Archive& ar,
                                          const unsigned int UNUSED(version))
{
  ar& GEOCAL_BASE_OBJECT_NVP(ImageGroundConnection);
  ar& GEOCAL_NVP2("original_image_ground_connection", igc);
  // Observers aren't saved: observe the connection again after a load.
  if constexpr(Archive::is_loading::value)
    igc->add_observer(*this);
}

GEOCAL_IMPLEMENT(ImageGroundConnection);
GEOCAL_IMPLEMENT(OffsetImageGroundConnection);
GEOCAL_IMPLEMENT(ImageGroundConnectionCopy);
#endif

//-----------------------------------------------------------------------
/// Initializer. As a convenience, if Img_mask or Ground_mask are null
/// pointer, we replace them with an empty CombinedImageMask or
/// CombinedGroundMask.
//-----------------------------------------------------------------------

void ImageGroundConnection::initialize(
    const std::shared_ptr<Dem>& d, const std::shared_ptr<RasterImage>& Img,
    const std::shared_ptr<RasterImageMultiBand>& Img_mb,
    const std::string& Title, const std::shared_ptr<ImageMask>& Img_mask,
    const std::shared_ptr<GroundMask>& Ground_mask)
{
  dem_ = d;
  image_ = Img;
  image_mb_ = Img_mb;
  title_ = Title;
  image_mask_ = Img_mask;
  ground_mask_ = Ground_mask;
  if(!image_mask_)
    image_mask_ = std::make_shared<CombinedImageMask>();
  if(!ground_mask_)
    ground_mask_ = std::make_shared<CombinedGroundMask>();
}

void ImageGroundConnection::image_mask(
    const std::shared_ptr<ImageMask>& Image_mask)
{
  image_mask_ = Image_mask;
  if(!image_mask_)
    image_mask_ = std::make_shared<CombinedImageMask>();
  notify_change();
}

void ImageGroundConnection::ground_mask(
    const std::shared_ptr<GroundMask>& Ground_mask)
{
  ground_mask_ = Ground_mask;
  if(!ground_mask_)
    ground_mask_ = std::make_shared<CombinedGroundMask>();
  notify_change();
}

//-----------------------------------------------------------------------
/// Return an array of look vector information. This is really
/// intended for use with python. This is nline x nsamp x 2 x 3 in
/// size, where we give the position first followed by the look vector.
//-----------------------------------------------------------------------

blitz::Array<double, 7> ImageGroundConnection::cf_look_vector_arr(
    int ln_start, int smp_start, int nline, int nsamp, int nsubpixel_line,
    int nsubpixel_sample, int nintegration_step) const
{
  CartesianFixedLookVector lv;
  std::shared_ptr<CartesianFixed> pos;
  blitz::Array<double, 7> res(nline, nsamp, nsubpixel_line, nsubpixel_sample,
                              nintegration_step, 2, 3);
  double fline_space = 1.0 / nsubpixel_line;
  double fsamp_space = 1.0 / nsubpixel_sample;
  double fline_start = fline_space / 2.0 - 0.5;
  double fsamp_start = fsamp_space / 2.0 - 0.5;
  for(int i = 0; i < nline; ++i)
    for(int j = 0; j < nsamp; ++j)
      for(int i2 = 0; i2 < nsubpixel_line; ++i2)
        for(int j2 = 0; j2 < nsubpixel_sample; ++j2) {
          ImageCoordinate ic(i + ln_start + fline_start + i2 * fline_space,
                             j + smp_start + fsamp_start + j2 * fsamp_space);
          cf_look_vector(ic, lv, pos);
          for(int k = 0; k < nintegration_step; ++k)
            for(int k2 = 0; k2 < 3; ++k2) {
              res(i, j, i2, j2, k, 0, k2) =
                  pos->position[static_cast<std::size_t>(k2)];
              res(i, j, i2, j2, k, 1, k2) =
                  lv.look_vector[static_cast<std::size_t>(k2)];
            }
        }
  return res;
}

//-----------------------------------------------------------------------
/// Return an array (size 2) that gives the collinearity
/// constraint. This is the difference between the predicted location
/// where the Ground_coor is seen in the image and the "actual" image
/// coordinates (e.g., determined from image matching).
///
/// There is a bit of freedom in what these exact equations are. This
/// is used by the Simultaneous Bundle Adjustment, and we just try to
/// vary parameters to minimize this. So this should return [0, 0] if
/// we exactly predict the location of Ic_actual for Ground_coor, and
/// should grow in size as we do a worse and worse prediction.
///
/// The default implementation is just this->image_coordinate(Gc) -
/// Ic_actual, however derived classes might use something that is
/// simpler/faster to calculate or is more stable
/// (e.g. IpiImageGroundConnection finds the difference in frame
/// coordinates.
//-----------------------------------------------------------------------

blitz::Array<double, 1> ImageGroundConnection::collinearity_residual(
    const GroundCoordinate& Gc, const ImageCoordinate& Ic_actual) const
{
  ImageCoordinate ic_pred = image_coordinate(Gc);
  Array<double, 1> res(2);
  res(0) = ic_pred.line - Ic_actual.line;
  res(1) = ic_pred.sample - Ic_actual.sample;
  return res;
}

//-----------------------------------------------------------------------
/// Return jacobian of collinearity_residual. The parameters for this
/// class should already have AutoDerivative extended for the jacobian
/// (e.g., call add_identity_gradient()).
///
/// We add the derivative wrt the CartesianFixed coordinates of the
/// Ground_coor (X, Y, Z in that order), at the end of the
/// Jacobian. So the total Jacobian is 2 x (number parameter + 3).
//-----------------------------------------------------------------------

blitz::Array<double, 2> ImageGroundConnection::collinearity_residual_jacobian(
    const GroundCoordinate& Gc, const ImageCoordinate& UNUSED(Ic_actual)) const
{
  Array<double, 2> res = image_coordinate_jac_parm(Gc);
  res.resizeAndPreserve(2, res.cols() + 3);
  res(Range::all(), Range(res.cols() - 3, toEnd)) =
      image_coordinate_jac_cf(*Gc.convert_to_cf());
  return res;
}

//-----------------------------------------------------------------------
/// After fitting an Igc, it is good to see how accurate the Igc
/// captures another Igc. This function take an Igc, and fixed height,
/// and generates a regular grid of the "True" line and sample. We
/// then project this to the surface using the Igc, and then use the
/// this Igc to calculate the line sample. If the Igc is perfect, it would
/// give the same values as "True".
///
/// The line/sample differences can sometimes be misleading, so we
/// also include ground distance in meters. Sometimes a large line
/// difference is actually a short distance on the ground, so isn't as
/// bad as it may seem.
///
/// This returns Nan where we can't calculate this (e.g., Igc fails)
///
/// This function could just be done in python, but we have it in C++
/// for performance. We may want to adjust what we calculate as we get
/// a better feel for how to characterize a Rsm. But this is our
/// initial version of this.
//-----------------------------------------------------------------------
void ImageGroundConnection::compare_igc(
    const ImageGroundConnection& Igc_true, int Number_line_spacing,
    int Number_sample_spacing, double Height,
    blitz::Array<double, 2>& True_line, blitz::Array<double, 2>& True_sample,
    blitz::Array<double, 2>& Calc_line, blitz::Array<double, 2>& Calc_sample,
    blitz::Array<double, 2>& Distance_true_vs_calc) const
{
  True_line.resize(Number_line_spacing, Number_sample_spacing);
  True_sample.resize(Number_line_spacing, Number_sample_spacing);
  Calc_line.resize(Number_line_spacing, Number_sample_spacing);
  Calc_sample.resize(Number_line_spacing, Number_sample_spacing);
  Distance_true_vs_calc.resize(Number_line_spacing, Number_sample_spacing);
  for(int i = 0; i < Number_line_spacing; ++i) {
    int ln = static_cast<int>(
        floor(number_line() / static_cast<double>(Number_line_spacing) * i));
    for(int j = 0; j < Number_sample_spacing; ++j) {
      int smp = static_cast<int>(floor(
          number_sample() / static_cast<double>(Number_sample_spacing) * j));
      True_line(i, j) = ln;
      True_sample(i, j) = smp;
      Distance_true_vs_calc(i, j) = std::numeric_limits<double>::quiet_NaN();
      try {
        ImageCoordinate iccalc;
        bool success;
        auto gp_true = Igc_true.ground_coordinate_approx_height(
            ImageCoordinate(ln, smp), Height);
        image_coordinate_with_status(*gp_true, iccalc, success);
        if(success) {
          Calc_line(i, j) = iccalc.line;
          Calc_sample(i, j) = iccalc.sample;
          if(iccalc.line >= 0 && iccalc.line < number_line() &&
             iccalc.sample >= 0 && iccalc.sample < number_sample()) {
            try {
              auto gp_calc =
                  Igc_true.ground_coordinate_approx_height(iccalc, Height);
              Distance_true_vs_calc(i, j) = distance(*gp_true, *gp_calc);
            } catch(const ImageGroundConnectionFailed&) {
              // Ignore failure, we just don't update Distance_true_vs_calc.
            }
          }
        } else {
          Calc_line(i, j) = std::numeric_limits<double>::quiet_NaN();
          Calc_sample(i, j) = std::numeric_limits<double>::quiet_NaN();
        }
      } catch(const ImageGroundConnectionFailed&) {
        Calc_line(i, j) = std::numeric_limits<double>::quiet_NaN();
        Calc_sample(i, j) = std::numeric_limits<double>::quiet_NaN();
      }
    }
  }
}

//-----------------------------------------------------------------------
/// Find a MapInfo that covers the ground coordinate of this
/// ImageGroundConnection. We calculate the ground coordinate of the
/// four corners, then find the MapInfo that covers those corners,
/// optionally adding a boundary in map pixels.  Depending on the
/// actual warping involved, this may or may not fully cover the edges
/// of the image.
///
/// The corners are the centres of the corner pixels (0 and number - 1),
/// not the outer corners of RasterImage's pixel convention, so the
/// cover can miss up to half an image pixel at the edges: that is what
/// Boundary is for. The centres are used because a connection can
/// refuse the outer half pixel (an orbit that ends at the first or last
/// line's time, for example).
//-----------------------------------------------------------------------

MapInfo ImageGroundConnection::cover(const MapInfo& Mi, int Boundary) const
{
  std::vector<std::shared_ptr<GroundCoordinate>> pt;
  pt.push_back(ground_coordinate(ImageCoordinate(0, 0)));
  pt.push_back(ground_coordinate(ImageCoordinate(0, number_sample() - 1)));
  pt.push_back(ground_coordinate(
      ImageCoordinate(number_line() - 1, number_sample() - 1)));
  pt.push_back(ground_coordinate(ImageCoordinate(number_line() - 1, 0)));
  return Mi.cover(pt, Boundary);
}

//-----------------------------------------------------------------------
/// Return the Jacobian of the image coordinates with respect to the
/// X, Y, and Z components of the CartesianFixed ground location.
//-----------------------------------------------------------------------

blitz::Array<double, 2>
ImageGroundConnection::image_coordinate_jac_cf(const CartesianFixed& Gc) const
{
  // Default is a central difference with a 1 m step. A one sided 0.1 m
  // step (as this was) is below the noise of an image_coordinate that is
  // solved iteratively (refraction, Ipi): elements were 1% to 33% off.
  // Where one side is outside the image (a ground point within a step of
  // the edge), take the one sided difference from the other.
  double eps = 1.0;
  blitz::Array<double, 2> res(2, 3);
  std::shared_ptr<CartesianFixed> gcx = Gc.convert_to_cf();
  std::optional<ImageCoordinate> ic0;
  auto ic_at = [&](int i, double step) -> std::optional<ImageCoordinate> {
    gcx->position[static_cast<std::size_t>(i)] =
        Gc.position[static_cast<std::size_t>(i)] + step;
    std::optional<ImageCoordinate> r;
    try {
      r = image_coordinate(*gcx);
    } catch(const ImageGroundConnectionFailed&) {
      r.reset();
    }
    gcx->position[static_cast<std::size_t>(i)] =
        Gc.position[static_cast<std::size_t>(i)];
    return r;
  };
  for(int i = 0; i < 3; ++i) {
    std::optional<ImageCoordinate> icp = ic_at(i, eps);
    std::optional<ImageCoordinate> icm = ic_at(i, -eps);
    double step = 2 * eps;
    if(!icp || !icm) {
      if(!ic0)
        ic0 = image_coordinate(Gc);
      if(!icp)
        icp = ic0;
      else
        icm = ic0;
      step = eps;
      if(!icp || !icm)
        throw ImageGroundConnectionFailed();
    }
    res(0, i) = (icp->line - icm->line) / step;
    res(1, i) = (icp->sample - icm->sample) / step;
  }
  return res;
}

//-----------------------------------------------------------------------
/// Return the Jacobian of the image coordinates with respect to the
/// X, Y, and Z components of the CartesianFixed ground location. This
/// is calculated by a finite difference of the given size.
//-----------------------------------------------------------------------

blitz::Array<double, 2>
ImageGroundConnection::image_coordinate_jac_cf_fd(const CartesianFixed& Gc,
                                                  double Step_size) const
{
  blitz::Array<double, 2> res(2, 3);
  ImageCoordinate ic0 = image_coordinate(Gc);
  std::shared_ptr<CartesianFixed> gcx = Gc.convert_to_cf();
  for(int i = 0; i < 3; ++i) {
    gcx->position[static_cast<std::size_t>(i)] += Step_size;
    ImageCoordinate ic = image_coordinate(*gcx);
    res(0, i) = (ic.line - ic0.line) / Step_size;
    res(1, i) = (ic.sample - ic0.sample) / Step_size;
    gcx->position[static_cast<std::size_t>(i)] =
        Gc.position[static_cast<std::size_t>(i)];
  }
  return res;
}

//-----------------------------------------------------------------------
/// Return the Jacobian of the image coordinates with respect to the
/// parameter_subset. This is calculated by finite difference, using a step
/// size given by Eps.
///
/// This changes the parameters while it runs, and puts them back before
/// returning (or throwing), so nothing else may use this object then.
//-----------------------------------------------------------------------

blitz::Array<double, 2> ImageGroundConnection::image_coordinate_jac_parm_fd(
    const GroundCoordinate& Gc, const blitz::Array<double, 1>& Eps)
{
  Array<double, 1> p0(parameter_subset());
  // The parameters with their gradients, put back at the end (a set of
  // plain values drops the gradients, P16 S7)
  ArrayAd<double, 1> p0_ad = parameter_with_derivative();
  Array<double, 2> jac_fd(2, p0.rows());
  if(Eps.rows() != p0.rows()) {
    Exception e;
    e << "Eps is not the expected size. parameter_subset size is " << p0.rows()
      << " but Eps size is " << Eps.rows();
    throw e;
  }
  ImageCoordinate ic0 = image_coordinate(Gc);
  try {
    for(int i = 0; i < Eps.rows(); ++i) {
      Array<double, 1> p = p0.copy();
      p(i) += Eps(i);
      parameter_subset(p);
      ImageCoordinate ic;
      bool success;
      image_coordinate_extended(Gc, ic, success);
      if(!success)
        throw ImageGroundConnectionFailed();
      jac_fd(0, i) = (ic.line - ic0.line) / Eps(i);
      jac_fd(1, i) = (ic.sample - ic0.sample) / Eps(i);
    }
  } catch(...) {
    restore_parameter(*this, p0, p0_ad);
    throw;
  }
  restore_parameter(*this, p0, p0_ad);
  return jac_fd;
}

//-----------------------------------------------------------------------
/// Return ground coordinate that is nearly the given height above
/// the reference surface. This is exact in the sense that the
/// returned point matches the image coordinate (to
/// igc.image_coordinate(res) = Ic up to roundoff errors), but it is
/// approximate in the sense that the height might not be exactly
/// the supplied height. This is similar to
/// CartesianFixed::reference_surface_intersect_approximate. A particular
/// implementation can be much faster than ground_coordinate_dem,
/// since it doesn't need to do ray tracing.
//-----------------------------------------------------------------------

std::shared_ptr<GroundCoordinate>
ImageGroundConnection::ground_coordinate_approx_height(
    const ImageCoordinate& Ic, double H) const
{
  // Default implementation just uses ground_coordinate_dem
  return ground_coordinate_dem(Ic, SimpleDem(H));
}

//-----------------------------------------------------------------------
/// Calculate the approximate resolution on the ground of a given
/// ImageCoordinate. This finds the intersection with the
/// reference surface for the given pixel, + 1 in the
/// line and sample direction. We find the difference in meters
/// between these points, and select the maximum value.
//-----------------------------------------------------------------------

double ImageGroundConnection::resolution_meter(const ImageCoordinate& Ic) const
{
  std::shared_ptr<GroundCoordinate> gc1 = ground_coordinate(Ic);
  std::shared_ptr<GroundCoordinate> gc2 =
      ground_coordinate(ImageCoordinate(Ic.line + 1, Ic.sample));
  std::shared_ptr<GroundCoordinate> gc3 =
      ground_coordinate(ImageCoordinate(Ic.line, Ic.sample + 1));
  double d1 = distance(*gc1, *gc2);
  double d2 = distance(*gc1, *gc3);
  return std::max(d1, d2);
}

//-----------------------------------------------------------------------
/// Footprint resolution in the line and sample direction. Note that
/// in general the footprint on the ground of a particular line is
/// *not* the same as the spacing between pixels in the
/// image. resolution_meter returns the spacing in the acquired image,
/// while this footprint is the size of a particular pixel on the
/// ground, including any overlap or underlap with surrounding
/// pixels.
///
/// Default implementation just returns the spacing between image
/// pixels, but derived classes should give the correct implementation
/// for what they are modeling.
//-----------------------------------------------------------------------

void ImageGroundConnection::footprint_resolution(
    int Line, int Sample, double& Line_resolution_meter,
    double& Sample_resolution_meter) const
{
  ImageCoordinate ic(Line, Sample);
  std::shared_ptr<GroundCoordinate> gc1 = ground_coordinate(ic);
  std::shared_ptr<GroundCoordinate> gc2 =
      ground_coordinate(ImageCoordinate(ic.line + 1, ic.sample));
  std::shared_ptr<GroundCoordinate> gc3 =
      ground_coordinate(ImageCoordinate(ic.line, ic.sample + 1));
  Line_resolution_meter = distance(*gc1, *gc2);
  Sample_resolution_meter = distance(*gc1, *gc3);
}

//-----------------------------------------------------------------------
/// Variation of resolution_meter that find the resolution of the
/// center pixel.
//-----------------------------------------------------------------------

double ImageGroundConnection::resolution_meter() const
{
  return resolution_meter(
      ImageCoordinate(number_line() / 2.0, number_sample() / 2.0));
}

// See base class for description
blitz::Array<double, 2> OffsetImageGroundConnection::image_coordinate_jac_parm(
    const GroundCoordinate& Gc) const
{
  Array<double, 2> rest = ig_->image_coordinate_jac_parm(Gc);
  Array<double, 2> res(2, 2 + rest.cols());
  res(0, 0) = 1;
  res(1, 1) = 1;
  res(1, 0) = 0;
  res(0, 1) = 0;
  if(rest.cols() > 0)
    res(Range::all(), Range(2, toEnd)) = rest;
  return res;
}

// See base class for description
blitz::Array<double, 1> OffsetImageGroundConnection::parameter() const
{
  Array<double, 1> rest = ig_->parameter();
  Array<double, 1> res(2 + rest.rows());
  res(0) = line_offset_.value();
  res(1) = sample_offset_.value();
  if(res.rows() > 2)
    res(Range(2, toEnd)) = rest;
  return res;
}

// See base class for description
ArrayAd<double, 1>
OffsetImageGroundConnection::parameter_with_derivative() const
{
  // The number of variables is the largest of the offsets' and the inner
  // connection's: the offsets have gradients of their own after
  // add_identity_gradient, also when the inner connection has no
  // parameters (finding 49: sized from the inner one alone, this raised).
  ArrayAd<double, 1> rest = ig_->parameter_with_derivative();
  int nvar = std::max({rest.number_variable(), line_offset_.number_variable(),
                       sample_offset_.number_variable()});
  ArrayAd<double, 1> res(2 + rest.rows(), nvar);
  res.value()(0) = line_offset_.value();
  res.value()(1) = sample_offset_.value();
  if(nvar > 0) {
    res.jacobian() = 0;
    if(!line_offset_.is_constant())
      res.jacobian()(0, Range(0, line_offset_.number_variable() - 1)) =
          line_offset_.gradient();
    if(!sample_offset_.is_constant())
      res.jacobian()(1, Range(0, sample_offset_.number_variable() - 1)) =
          sample_offset_.gradient();
  }
  if(rest.rows() > 0) {
    res.value()(Range(2, toEnd)) = rest.value();
    if(rest.number_variable() > 0)
      res.jacobian()(Range(2, toEnd), Range(0, rest.number_variable() - 1)) =
          rest.jacobian();
  }
  return res;
}

// See base class for description
void OffsetImageGroundConnection::parameter(const blitz::Array<double, 1>& Parm)
{
  if(Parm.rows() != parameter().rows()) {
    Exception e;
    e << "Expected parameter to have " << parameter().rows()
      << " rows, but got " << Parm.rows();
    throw e;
  }
  line_offset_ = Parm(0);
  sample_offset_ = Parm(1);
  if(Parm.rows() > 2)
    ig_->parameter(Parm(Range(2, toEnd)));
}

void OffsetImageGroundConnection::parameter_with_derivative(
    const ArrayAd<double, 1>& Parm)
{
  if(Parm.rows() != parameter().rows()) {
    Exception e;
    e << "Expected parameter to have " << parameter().rows()
      << " rows, but got " << Parm.rows();
    throw e;
  }
  line_offset_ = Parm(0);
  sample_offset_ = Parm(1);
  if(Parm.rows() > 2)
    ig_->parameter_with_derivative(Parm(Range(2, toEnd)));
}

blitz::Array<bool, 1> OffsetImageGroundConnection::parameter_mask() const
{
  Array<bool, 1> rest = ig_->parameter_mask();
  Array<bool, 1> res(2 + rest.rows());
  res(0) = true;
  res(1) = true;
  if(res.rows() > 2)
    res(Range(2, toEnd)) = rest;
  return res;
}

// See base class for description
std::vector<std::string> OffsetImageGroundConnection::parameter_name() const
{
  std::vector<std::string> res;
  res.emplace_back("Line offset");
  res.emplace_back("Sample offset");
  std::vector<std::string> rest(ig_->parameter_name());
  res.insert(res.end(), rest.begin(), rest.end());
  return res;
}

void ImageGroundConnectionCopy::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "ImageGroundConnectionCopy:\n"
     << "  Underlying Igc:\n";
  opad << *igc_original() << "\n";
  opad.strict_sync();
  Os << "  Dem:\n";
  opad << dem() << "\n";
  opad.strict_sync();
  if(image()) {
    Os << "  Image:\n";
    opad << *image() << "\n";
    opad.strict_sync();
  }
  if(image_multi_band()) {
    Os << "  Image multi-band:\n";
    opad << *image_multi_band() << "\n";
    opad.strict_sync();
  }
  Os << "  Title: " << title() << "\n"
     << "  Image mask:\n";
  opad << *image_mask() << "\n";
  opad.strict_sync();
  Os << "  Ground mask:\n";
  opad << *ground_mask() << "\n";
  opad.strict_sync();
}
