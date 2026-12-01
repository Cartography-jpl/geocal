#include "rsm_image_ground_connection.h"
#include "geocal_serialize_support.h"
#include "ostream_pad.h"
#include <algorithm>
#include <cmath>
#include <utility>
using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void RsmImageGroundConnection::serialize(Archive& ar,
                                         const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(ImageGroundConnection);
  ar& GEOCAL_NVP_(rsm);
  GEOCAL_SPLIT_SAVE_LOAD(ar, version);
}

template<class Archive>
void RsmImageGroundConnection::save(
    [[maybe_unused]] Archive& ar,
    [[maybe_unused]] const unsigned int version) const
{
  // Nothing more to do
}

template<class Archive>
void RsmImageGroundConnection::load([[maybe_unused]] Archive& ar,
                                    [[maybe_unused]] const unsigned int version)
{
  if(rsm_)
    add_object(rsm_);
}

GEOCAL_IMPLEMENT(RsmImageGroundConnection);
#endif

void RsmImageGroundConnection::cf_look_vector(
    const ImageCoordinate& Ic, CartesianFixedLookVector& Lv,
    std::shared_ptr<CartesianFixed>& P) const
{
  // From the top of the RSM's z range, down to its bottom (an RSM has
  // no sensor position): as every other connection, the vector points
  // toward the ground, so Dem::intersect and the ray casters walk to it
  // (finding 38: this was a point at the initial guess z and the vector
  // 10 up). For a coordinate system whose z isn't up (a local
  // rectangular one), "top" is the end of the z range farther from the
  // earth's centre.
  double ztop = rsm_->rsm_base()->max_z();
  double zbottom = rsm_->rsm_base()->min_z();
  if(ztop - zbottom < 10)
    zbottom = ztop - 10;
  std::shared_ptr<GroundCoordinate> gc1 = rsm_->ground_coordinate_z(Ic, ztop);
  std::shared_ptr<GroundCoordinate> gc2 =
      rsm_->ground_coordinate_z(Ic, zbottom);
  if(gc1->height_reference_surface() < gc2->height_reference_surface())
    std::swap(gc1, gc2);
  P = gc1->convert_to_cf();
  std::shared_ptr<CartesianFixed> ec2 = gc2->convert_to_cf();
  Lv.look_vector[0] = ec2->position[0] - P->position[0];
  Lv.look_vector[1] = ec2->position[1] - P->position[1];
  Lv.look_vector[2] = ec2->position[2] - P->position[2];
}

void RsmImageGroundConnection::image_coordinate_extended(
    const GroundCoordinate& Gc, ImageCoordinate& Res, bool& Success) const
{
  bool in_valid_range;
  rsm_->image_coordinate(Gc, Res, in_valid_range);
  if(std::isnan(Res.line) || std::isnan(Res.sample))
    Success = false;
  else
    Success = true;
}

ImageCoordinate
RsmImageGroundConnection::image_coordinate(const GroundCoordinate& Gc) const
{
  ImageCoordinate res;
  bool in_valid_range;
  rsm_->image_coordinate(Gc, res, in_valid_range);
  if(!in_valid_range || std::isnan(res.line) || std::isnan(res.sample))
    throw ImageGroundConnectionFailed();
  return res;
}

void RsmImageGroundConnection::image_coordinate_with_status(
    const GroundCoordinate& Gc, ImageCoordinate& Res, bool& Success) const
{
  bool in_valid_range;
  rsm_->image_coordinate(Gc, Res, in_valid_range);
  if(!in_valid_range || std::isnan(Res.line) || std::isnan(Res.sample))
    Success = false;
  else
    Success = true;
}

Array<double, 2> RsmImageGroundConnection::image_coordinate_jac_cf(
    const CartesianFixed& Gc) const
{
  firstIndex i1;
  secondIndex i2;
  thirdIndex i3;
  Array<double, 2> res(2, 3);
  double x, y, z;
  rsm_->coordinate_converter()->convert_to_coordinate(Gc, x, y, z);
  Array<double, 2> dxyz_dcf(3, 3);
  std::shared_ptr<CartesianFixed> gc2 = Gc.convert_to_cf();
  const double eps = 10;
  for(int i = 0; i < 3; ++i) {
    gc2->position[static_cast<std::size_t>(i)] += eps;
    double x2, y2, z2;
    rsm_->coordinate_converter()->convert_to_coordinate(*gc2, x2, y2, z2);
    dxyz_dcf(0, i) = (x2 - x) / eps;
    dxyz_dcf(1, i) = (y2 - y) / eps;
    dxyz_dcf(2, i) = (z2 - z) / eps;
    gc2->position[static_cast<std::size_t>(i)] -= eps;
  }
  Array<double, 2> jac_xyz = rsm_->image_coordinate_jacobian(x, y, z);
  res = sum(jac_xyz(i1, i3) * dxyz_dcf(i3, i2), i3);
  return res;
}

std::shared_ptr<GroundCoordinate>
RsmImageGroundConnection::ground_coordinate_dem(const ImageCoordinate& Ic,
                                                const Dem& D) const
{
  try {
    return rsm_->ground_coordinate(Ic, D);
  } catch(const ConvergenceFailure& E_original) {
    throw ImageGroundConnectionFailed();
  }
}

std::shared_ptr<GroundCoordinate>
RsmImageGroundConnection::ground_coordinate_approx_height(
    const ImageCoordinate& Ic, double H) const
{
  try {
    return rsm_->ground_coordinate_approx_height(Ic, H);
  } catch(const ConvergenceFailure& E_original) {
    throw ImageGroundConnectionFailed();
  }
}

//-----------------------------------------------------------------------
/// Number of lines of the image. Without an image, the full number of
/// lines of the Rsm's RsmId (FULLR) if it has one, otherwise one past
/// the last line of its RsmBase (finding 210: this was 0, so
/// Rpc::generate_rpc had nothing to fit).
//-----------------------------------------------------------------------

int RsmImageGroundConnection::number_line() const
{
  if(image() || image_multi_band() || !rsm_)
    return ImageGroundConnection::number_line();
  if(rsm_->rsm_id() && rsm_->rsm_id()->full_number_line() &&
     *rsm_->rsm_id()->full_number_line() > 0)
    return *rsm_->rsm_id()->full_number_line();
  return rsm_->rsm_base() ? std::max(rsm_->rsm_base()->max_line() + 1, 0) : 0;
}

//-----------------------------------------------------------------------
/// Number of samples of the image. Without an image, the full number
/// of samples of the Rsm's RsmId (FULLC) if it has one, otherwise one
/// past the last sample of its RsmBase.
//-----------------------------------------------------------------------

int RsmImageGroundConnection::number_sample() const
{
  if(image() || image_multi_band() || !rsm_)
    return ImageGroundConnection::number_sample();
  if(rsm_->rsm_id() && rsm_->rsm_id()->full_number_sample() &&
     *rsm_->rsm_id()->full_number_sample() > 0)
    return *rsm_->rsm_id()->full_number_sample();
  return rsm_->rsm_base() ? std::max(rsm_->rsm_base()->max_sample() + 1, 0) : 0;
}

void RsmImageGroundConnection::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "RsmImageGroundConnection" << "\n"
     << "  Rsm: \n";
  opad << *rsm_ << "\n";
  opad.strict_sync();
}
