#include "rpc_image_ground_connection.h"
#include "simple_dem.h"
#include "geocal_serialize_support.h"
#include <cmath>
using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void RpcImageGroundConnection::serialize(
    Archive& ar, [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(ImageGroundConnection);
  ar& GEOCAL_NVP_(rpc) & GEOCAL_NVP_(fit_height_offset);
}

GEOCAL_IMPLEMENT(RpcImageGroundConnection);
#endif

// See base class for description
Array<double, 1> RpcImageGroundConnection::parameter() const
{
  Array<double, 1> res(static_cast<int>(rpc_->line_numerator.size() +
                                        rpc_->sample_numerator.size() + 1));
  int j = 0;
  for(std::size_t i = 0; i < rpc_->fit_line_numerator.size(); ++i)
    res(j++) = rpc_->line_numerator[i];
  for(std::size_t i = 0; i < rpc_->fit_sample_numerator.size(); ++i)
    res(j++) = rpc_->sample_numerator[i];
  res(j++) = rpc_->height_offset;
  return res;
}

std::vector<std::string> RpcImageGroundConnection::parameter_name() const
{
  std::vector<std::string> res;
  res.reserve(rpc_->fit_line_numerator.size() +
              rpc_->fit_sample_numerator.size() + 1);
  for(int i = 0; i < static_cast<int>(rpc_->fit_line_numerator.size()); ++i)
    res.push_back("RPC Line Numerator Parameter " + std::to_string(i));
  for(int i = 0; i < static_cast<int>(rpc_->fit_sample_numerator.size()); ++i)
    res.push_back("RPC Sample Numerator Parameter " + std::to_string(i));
  res.emplace_back("RPC Height Offset");
  return res;
}

blitz::Array<bool, 1> RpcImageGroundConnection::parameter_mask() const
{
  Array<bool, 1> res(static_cast<int>(rpc_->fit_line_numerator.size() +
                                      rpc_->fit_sample_numerator.size() + 1));
  int j = 0;
  for(bool f : rpc_->fit_line_numerator)
    res(j++) = f;
  for(bool f : rpc_->fit_sample_numerator)
    res(j++) = f;
  res(j++) = fit_height_offset();
  return res;
}

void RpcImageGroundConnection::cf_look_vector(
    const ImageCoordinate& Ic, CartesianFixedLookVector& Lv,
    std::shared_ptr<CartesianFixed>& P) const
{
  // From the top of the RPC's height range, down to its bottom (an RPC
  // has no sensor position): as every other connection, the vector
  // points toward the ground, so Dem::intersect and the ray casters walk
  // to it (finding 38: this was a point at the height offset and the
  // vector 10 m up). The chord through the whole range follows the
  // RPC's line of sight best over the heights where the ground is.
  double htop = rpc_->height_offset + std::fabs(rpc_->height_scale);
  double hbottom = rpc_->height_offset - std::fabs(rpc_->height_scale);
  if(htop - hbottom < 10)
    hbottom = htop - 10;
  std::shared_ptr<GroundCoordinate> gc1 = rpc_->ground_coordinate(Ic, htop);
  std::shared_ptr<GroundCoordinate> gc2 = rpc_->ground_coordinate(Ic, hbottom);
  P = gc1->convert_to_cf();
  std::shared_ptr<CartesianFixed> ec2 = gc2->convert_to_cf();
  Lv.look_vector[0] = ec2->position[0] - P->position[0];
  Lv.look_vector[1] = ec2->position[1] - P->position[1];
  Lv.look_vector[2] = ec2->position[2] - P->position[2];
}

void RpcImageGroundConnection::parameter(const blitz::Array<double, 1>& Parm)
{
  int size = static_cast<int>(rpc_->line_numerator.size() +
                              rpc_->sample_numerator.size() + 1);
  if(Parm.rows() != size) {
    Exception e;
    e << "Parm is the wrong size\n"
      << "  Parm size:     " << Parm.rows() << "\n"
      << "  Expected size: " << size << "\n";
    throw e;
  }
  int j = 0;
  for(std::size_t i = 0; i < rpc_->fit_line_numerator.size(); ++i)
    rpc_->line_numerator[i] = Parm(j++);
  for(std::size_t i = 0; i < rpc_->fit_sample_numerator.size(); ++i)
    rpc_->sample_numerator[i] = Parm(j++);
  rpc_->height_offset = Parm(j++);
  notify_change();
}

Array<double, 2> RpcImageGroundConnection::image_coordinate_jac_cf(
    const CartesianFixed& Gc) const
{
  firstIndex i1;
  secondIndex i2;
  thirdIndex i3;
  Array<double, 2> res(2, 3);
  // The RPC's latitude, longitude and height (geodetic for the earth,
  // planetocentric for a planet)
  double lat0, lon0, h0;
  rpc_->rpc_lat_lon_height(Gc, lat0, lon0, h0);
  Array<double, 2> dgeod_decr(3, 3);
  std::shared_ptr<CartesianFixed> gc2 = Gc.convert_to_cf();
  const double eps = 10;
  for(int i = 0; i < 3; ++i) {
    gc2->position[static_cast<std::size_t>(i)] += eps;
    double lat, lon, h;
    rpc_->rpc_lat_lon_height(*gc2, lat, lon, h);
    dgeod_decr(0, i) = (lat - lat0) / eps;
    dgeod_decr(1, i) = (lon - lon0) / eps;
    dgeod_decr(2, i) = (h - h0) / eps;
    gc2->position[static_cast<std::size_t>(i)] -= eps;
  }
  Array<double, 2> jac_geod = rpc_->image_coordinate_jac(lat0, lon0, h0);
  res = sum(jac_geod(i1, i3) * dgeod_decr(i3, i2), i3);
  return res;
}

blitz::Array<double, 2> RpcImageGroundConnection::image_coordinate_jac_parm(
    const GroundCoordinate& Gc) const
{
  Array<double, 2> res = rpc_->image_coordinate_jac_parm(Gc);
  if(fit_height_offset()) {
    res.resizeAndPreserve(res.rows(), res.cols() + 1);
    double lat, lon, h;
    rpc_->rpc_lat_lon_height(Gc, lat, lon, h);
    Array<double, 2> jac_geod = rpc_->image_coordinate_jac(lat, lon, h);
    // Negative here because increasing height_offset is like
    // decreasing the height passed to the RPC
    res(0, res.cols() - 1) = -jac_geod(0, 2);
    res(1, res.cols() - 1) = -jac_geod(1, 2);
  }
  return res;
}
