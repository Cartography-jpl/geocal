#include "geocal_build_config.h"
#include "velocity_aberration_exact.h"
#include "geocal_matrix.h"
#include "geocal_serialize_support.h"
#include "ecr.h"
#include <array>

using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void VelocityAberrationExact::serialize(Archive& ar,
                                        const unsigned int UNUSED(version))
{
  ar& GEOCAL_BASE_OBJECT_NVP(VelocityAberration);
}

GEOCAL_IMPLEMENT(VelocityAberrationExact);
#endif

CartesianFixedLookVector VelocityAberrationExact::aberration_calc(
    const GroundCoordinate& Spacecraft_pos,
    const GroundCoordinate& Gc_uncorrected,
    const std::array<double, 3>& Velocity_cf, bool Forward_calc) const
{
  if(Spacecraft_pos.naif_code() != Ecr::EARTH_NAIF_CODE)
    throw Exception("VelocityAberrationExact only works with Earth data");
  // Turns out this function can be a bit of a bottle neck. We use
  // fixed size arrays here for speed, even though it is a little less
  // clear than blitz arrays.

  // Velocity of earth
  const std::array<double, 3> omega = {0, 0, 7.292115e-5};

  std::array<double, 3> d{}, vel_a{}, p_hat{}, v_hat{}, k_hat{}, i_hat{},
      p_hat_prime{};
  CartesianFixedLookVector lv(Spacecraft_pos, Gc_uncorrected);
  d[0] = -lv.look_vector[0];
  d[1] = -lv.look_vector[1];
  d[2] = -lv.look_vector[2];
  cross(omega, d, vel_a);
  vel_a[0] += Velocity_cf[0];
  vel_a[1] += Velocity_cf[1];
  vel_a[2] += Velocity_cf[2];
  auto t = lv.direction();
  p_hat[0] = t[0];
  p_hat[1] = t[1];
  p_hat[2] = t[2];
  double v = norm(vel_a);
  v_hat[0] = vel_a[0] / v;
  v_hat[1] = vel_a[1] / v;
  v_hat[2] = vel_a[2] / v;
  double theta = acos(dot(p_hat, v_hat));
  // cos(theta') = (cos(theta) - beta) / (1 - beta cos(theta)). The reverse
  // is the same with -beta.
  double beta = (Forward_calc ? 1 : -1) * v / Constant::speed_of_light;
  double theta_prime = acos((cos(theta) - beta) / (1 - beta * cos(theta)));
  cross(p_hat, v_hat, k_hat);
  double stheta = sin(theta);
  k_hat[0] /= stheta;
  k_hat[1] /= stheta;
  k_hat[2] /= stheta;
  cross(v_hat, k_hat, i_hat);
  double ctheta_prime = cos(theta_prime);
  double stheta_prime = sin(theta_prime);
  p_hat_prime[0] = v_hat[0] * ctheta_prime + i_hat[0] * stheta_prime;
  p_hat_prime[1] = v_hat[1] * ctheta_prime + i_hat[1] * stheta_prime;
  p_hat_prime[2] = v_hat[2] * ctheta_prime + i_hat[2] * stheta_prime;
  return CartesianFixedLookVector(p_hat_prime[0], p_hat_prime[1],
                                  p_hat_prime[2]);
}
