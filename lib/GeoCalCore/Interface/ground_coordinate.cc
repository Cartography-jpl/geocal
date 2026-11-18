#include "geocal_build_config.h"
#include "ground_coordinate.h"
#include "geocal_matrix.h"
#include "geocal_autoderivative_quaternion.h"
#include "geocal_serialize_support.h"
#include <cmath>
#ifdef HAVE_SPICE
#include "spice_helper.h"
#endif
#ifdef HAVE_SDP
#include "sdp_helper.h"
#endif

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void GroundCoordinate::serialize(Archive& UNUSED(ar),
                                 const unsigned int UNUSED(version))
{
  GEOCAL_GENERIC_BASE(GroundCoordinate);
}

template<class Archive>
void CartesianFixed::serialize(Archive& ar, const unsigned int UNUSED(version))
{
  GEOCAL_GENERIC_BASE(GroundCoordinate);
  GEOCAL_BASE(CartesianFixed, GroundCoordinate);
  ar& GEOCAL_NVP(position);
}

template<class Archive>
void CartesianInertial::serialize(Archive& ar,
                                  const unsigned int UNUSED(version))
{
  GEOCAL_GENERIC_BASE(CartesianInertial);
  ar& GEOCAL_NVP(position);
}

GEOCAL_IMPLEMENT(GroundCoordinate);
GEOCAL_IMPLEMENT(CartesianFixed);
GEOCAL_IMPLEMENT(CartesianInertial);
#endif

inline double sqr(double x)
{
  return x * x;
}

/****************************************************************/ /**
  Each toolkit supplies methods to convert to and from CartesianInertial.
*******************************************************************/
class DummyToolkitCoordinateInterface : public ToolkitCoordinateInterface {
public:
  void to_inertial(int UNUSED(Body_id), const Time& UNUSED(T),
                   const CartesianFixed& UNUSED(From),
                   CartesianInertial& UNUSED(To)) override
  {
    throw Exception("Need to have either SPICE or SDP toolkit available to "
                    "convert from CartesianFixed to CartesianInertial.");
  }
  void to_inertial(int UNUSED(Body_id), const Time& UNUSED(T),
                   const CartesianFixed& UNUSED(From),
                   const std::array<double, 3>& UNUSED(Vel_c),
                   CartesianInertial& UNUSED(To),
                   std::array<double, 3>& UNUSED(Vel_ci)) override
  {
    throw Exception("Need to have either SPICE or SDP toolkit available to "
                    "convert from CartesianFixed to CartesianInertial.");
  }
  void to_fixed(int UNUSED(Body_id), const Time& UNUSED(T),
                const CartesianInertial& UNUSED(From),
                CartesianFixed& UNUSED(To)) override
  {
    throw Exception("Need to have either SPICE or SDP toolkit available to "
                    "convert from CartesianInertial to CartesianFixed.");
  }

  Matrix<double, 3> to_fixed(int UNUSED(Body_id),
                             const Time& UNUSED(T)) override
  {
    throw Exception("Need to have either SPICE or SDP toolkit available to "
                    "convert from CartesianInertial to CartesianFixed.");
  }
};

#ifdef HAVE_SPICE
ToolkitCoordinateInterface* CartesianFixed::toolkit_coordinate_interface =
    new SpiceToolkitCoordinateInterface();
#else
#ifdef HAVE_SDP
ToolkitCoordinateInterface* CartesianFixed::toolkit_coordinate_interface =
    new SdpToolkitCoordinateInterface();
#else
ToolkitCoordinateInterface* CartesianFixed::toolkit_coordinate_interface =
    new DummyToolkitCoordinateInterface();
#endif
#endif

//-----------------------------------------------------------------------
/// \ingroup Miscellaneous
/// Distance in meters between ground coordinates. This is the
/// distance of the points in 3 space, i.e. it is not distance along a
/// geodesic or anything like that.
//-----------------------------------------------------------------------

double GeoCal::distance(const GroundCoordinate& G1, const GroundCoordinate& G2)
{
  if(G1.naif_code() != G2.naif_code()) {
    Exception e;
    e << "NAIF codes in distance function don't match\n"
      << "  G1 NAIF code: " << G1.naif_code() << "\n"
      << "  G2 NAIF code: " << G2.naif_code() << "\n";
    throw e;
  }
  std::array<double, 3> t1 = G1.convert_to_cf()->position;
  std::array<double, 3> t2 = G2.convert_to_cf()->position;
  return sqrt(sqr(t1[0] - t2[0]) + sqr(t1[1] - t2[1]) + sqr(t1[2] - t2[2]));
}

//-----------------------------------------------------------------------
/// \ingroup Miscellaneous
/// Convert including velocity.
//-----------------------------------------------------------------------

void GeoCal::convert_position_and_velocity(
    const Time& T, const CartesianFixed& Cf,
    const std::array<double, 3>& Vel_cf, std::shared_ptr<CartesianInertial>& Ci,
    std::array<double, 3>& Vel_ci)
{
  Ci = Cf.convert_to_ci(T);
  Matrix<double, 6> m = Cf.cf_to_ci_with_vel(T);
  std::array<double, 6> from{}, to{};
  from[0] = Cf.position[0];
  from[1] = Cf.position[1];
  from[2] = Cf.position[2];
  from[3] = Vel_cf[0];
  from[4] = Vel_cf[1];
  from[5] = Vel_cf[2];
  mul(m, from, to);
  Vel_ci[0] = to[3];
  Vel_ci[1] = to[4];
  Vel_ci[2] = to[5];
}

//-----------------------------------------------------------------------
/// \ingroup Miscellaneous
/// Convert including velocity.
//-----------------------------------------------------------------------

void GeoCal::convert_position_and_velocity(
    const TimeWithDerivative& T, const CartesianFixed& Cf,
    const std::array<AutoDerivative<double>, 3>& Cf_with_der,
    const std::array<AutoDerivative<double>, 3>& Vel_cf,
    std::shared_ptr<CartesianInertial>& Ci,
    std::array<AutoDerivative<double>, 3>& Ci_with_der,
    std::array<AutoDerivative<double>, 3>& Vel_ci,
    boost::math::quaternion<AutoDerivative<double>>& Cf_to_ci_q)
{
  Ci = Cf.convert_to_ci(T.value());
  Matrix<double, 6> m = Cf.cf_to_ci_with_vel(T.value());

  const double eps = 1e-3;
  Matrix<double, 6> meps = Cf.cf_to_ci_with_vel(T.value() + eps);
  blitz::Array<double, 1> tmg(T.gradient());
  Matrix<AutoDerivative<double>, 6> mder;
  for(std::size_t i = 0; i < 6; ++i)
    for(std::size_t j = 0; j < 6; ++j) {
      blitz::Array<double, 1> g((meps[i][j] - m[i][j]) / eps * tmg);
      mder[i][j] = AutoDerivative<double>(m[i][j], g);
    }
  std::array<AutoDerivative<double>, 6> from, to;
  from[0] = Cf_with_der[0];
  from[1] = Cf_with_der[1];
  from[2] = Cf_with_der[2];
  from[3] = Vel_cf[0];
  from[4] = Vel_cf[1];
  from[5] = Vel_cf[2];
  mul(mder, from, to);
  Ci_with_der[0] = to[0];
  Ci_with_der[1] = to[1];
  Ci_with_der[2] = to[2];
  Vel_ci[0] = to[3];
  Vel_ci[1] = to[4];
  Vel_ci[2] = to[5];

  // Use the matrix with its time derivative (this used to use the plain
  // matrix, so the rotation had no time derivative).
  Matrix<AutoDerivative<double>, 3> m2;
  for(std::size_t i = 0; i < 3; ++i)
    for(std::size_t j = 0; j < 3; ++j)
      m2[i][j] = mder[i][j];
  Cf_to_ci_q = matrix_to_quaternion(m2);
  normalize(Cf_to_ci_q);
}

//-----------------------------------------------------------------------
/// \ingroup Miscellaneous
/// Convert including velocity.
//-----------------------------------------------------------------------

void GeoCal::convert_position_and_velocity(
    const Time& T, const CartesianInertial& Ci,
    const std::array<double, 3>& Vel_ci, std::shared_ptr<CartesianFixed>& Cf,
    std::array<double, 3>& Vel_cf, boost::math::quaternion<double>& Ci_to_cf_q)
{
  Cf = Ci.convert_to_cf(T);
  Matrix<double, 6> m = Ci.ci_to_cf_with_vel(T);
  std::array<double, 6> from{}, to{};
  from[0] = Ci.position[0];
  from[1] = Ci.position[1];
  from[2] = Ci.position[2];
  from[3] = Vel_ci[0];
  from[4] = Vel_ci[1];
  from[5] = Vel_ci[2];
  mul(m, from, to);
  Vel_cf[0] = to[3];
  Vel_cf[1] = to[4];
  Vel_cf[2] = to[5];
  Matrix<double, 3> m2{};
  for(std::size_t i = 0; i < 3; ++i)
    for(std::size_t j = 0; j < 3; ++j)
      m2[i][j] = m[i][j];
  Ci_to_cf_q = matrix_to_quaternion(m2);
  normalize(Ci_to_cf_q);
}

//-----------------------------------------------------------------------
/// \ingroup Miscellaneous
/// Convert including velocity.
//-----------------------------------------------------------------------

void GeoCal::convert_position_and_velocity(
    const TimeWithDerivative& T, const CartesianInertial& Ci,
    const std::array<AutoDerivative<double>, 3>& Ci_with_der,
    const std::array<AutoDerivative<double>, 3>& Vel_ci,
    std::shared_ptr<CartesianFixed>& Cf,
    std::array<AutoDerivative<double>, 3>& Cf_with_der,
    std::array<AutoDerivative<double>, 3>& Vel_cf,
    boost::math::quaternion<AutoDerivative<double>>& Ci_to_cf_q)
{
  Cf = Ci.convert_to_cf(T.value());
  Matrix<double, 6> m = Ci.ci_to_cf_with_vel(T.value());

  const double eps = 1e-3;
  Matrix<double, 6> meps = Ci.ci_to_cf_with_vel(T.value() + eps);
  blitz::Array<double, 1> tmg(T.gradient());
  Matrix<AutoDerivative<double>, 6> mder;
  for(std::size_t i = 0; i < 6; ++i)
    for(std::size_t j = 0; j < 6; ++j) {
      blitz::Array<double, 1> g((meps[i][j] - m[i][j]) / eps * tmg);
      mder[i][j] = AutoDerivative<double>(m[i][j], g);
    }
  std::array<AutoDerivative<double>, 6> from, to;
  from[0] = Ci_with_der[0];
  from[1] = Ci_with_der[1];
  from[2] = Ci_with_der[2];
  from[3] = Vel_ci[0];
  from[4] = Vel_ci[1];
  from[5] = Vel_ci[2];
  mul(mder, from, to);
  Cf_with_der[0] = to[0];
  Cf_with_der[1] = to[1];
  Cf_with_der[2] = to[2];
  Vel_cf[0] = to[3];
  Vel_cf[1] = to[4];
  Vel_cf[2] = to[5];

  // Use the matrix with its time derivative (this used to use the plain
  // matrix, so the rotation had no time derivative).
  Matrix<AutoDerivative<double>, 3> m2;
  for(std::size_t i = 0; i < 3; ++i)
    for(std::size_t j = 0; j < 3; ++j)
      m2[i][j] = mder[i][j];
  Ci_to_cf_q = matrix_to_quaternion(m2);
  normalize(Ci_to_cf_q);
}
