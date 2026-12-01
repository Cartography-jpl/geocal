#include "unit_test_support.h"
#include "spice_kepler_orbit.h"
#include "spice_helper.h"
#include "constant.h"
using namespace GeoCal;

class SpiceKeplerOrbitFixture : public GlobalFixture {
public:
  SpiceKeplerOrbitFixture()
  {
    // Elements are rp (km), ecc, inc, lnode, argp, m0 (all radians), epoch
    // (ET) and mu (km^3 / s^2)
    elem.resize(8);
    a = 7000.0;
    ecc = 0.01;
    inc = 98.0 * Constant::deg_to_rad;
    mu = 398600.4355070226; // The constant used by spice_oscelt
    elem = a * (1 - ecc), ecc, inc, 1.0, 0.5, 0.3, 0.0, mu;
    t0 = Time::time_et(0.0);
  }
  std::shared_ptr<SpiceKeplerOrbit> orbit() const
  {
    return std::make_shared<SpiceKeplerOrbit>(elem, t0 - 1e5, t0 + 1e5);
  }
  blitz::Array<double, 1> elem;
  double a, ecc, inc, mu;
  Time t0;
};

namespace {
double norm3(const std::array<double, 3>& v)
{
  return sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}
}

BOOST_FIXTURE_TEST_SUITE(spice_kepler_orbit, SpiceKeplerOrbitFixture)

BOOST_AUTO_TEST_CASE(conserved_quantities)
{
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  std::shared_ptr<SpiceKeplerOrbit> orb = orbit();
  BOOST_CHECK_MATRIX_CLOSE_TOL(orb->elements(), elem, 1e-12);
  double mu_m = mu * 1e9; // m^3 / s^2
  double am = a * 1000;
  for(double dt : {0.0, 100.0, 1234.5, 3000.0, -2500.0}) {
    std::shared_ptr<OrbitData> od = orb->orbit_data(t0 + dt);
    std::array<double, 3> p = od->position_ci()->position;
    std::array<double, 3> v = od->velocity_ci();
    double r = norm3(p);
    // Distance is between perigee and apogee
    BOOST_CHECK(r >= am * (1 - ecc) * (1 - 1e-9));
    BOOST_CHECK(r <= am * (1 + ecc) * (1 + 1e-9));
    // Vis-viva equation: v^2 = mu (2 / r - 1 / a)
    BOOST_CHECK_CLOSE(norm3(v) * norm3(v), mu_m * (2 / r - 1 / am), 1e-8);
    // Angular momentum: size sqrt(mu a (1 - e^2)), and the z component gives
    // the inclination
    std::array<double, 3> h = {{p[1] * v[2] - p[2] * v[1],
                                p[2] * v[0] - p[0] * v[2],
                                p[0] * v[1] - p[1] * v[0]}};
    BOOST_CHECK_CLOSE(norm3(h), sqrt(mu_m * am * (1 - ecc * ecc)), 1e-8);
    BOOST_CHECK_CLOSE(h[2] / norm3(h), cos(inc), 1e-6);
  }
  // At the epoch with mean anomaly 0.3 we haven't reached perigee yet: check
  // the radial velocity sign. Mean anomaly increases from 0.3, perigee is at
  // 2 pi, so r increases from epoch until apogee at pi.
  std::array<double, 3> p0 = orb->orbit_data(t0)->position_ci()->position;
  std::array<double, 3> v0 = orb->orbit_data(t0)->velocity_ci();
  BOOST_CHECK(p0[0] * v0[0] + p0[1] * v0[1] + p0[2] * v0[2] > 0);
}

BOOST_AUTO_TEST_CASE(period)
{
  if(!SpiceHelper::spice_available())
    return;
  std::shared_ptr<SpiceKeplerOrbit> orb = orbit();
  double local_period = 2 * Constant::pi * sqrt(a * a * a / mu); // seconds
  Time t = t0 + 321.0;
  std::array<double, 3> p1 = orb->orbit_data(t)->position_ci()->position;
  std::array<double, 3> p2 =
      orb->orbit_data(t + local_period)->position_ci()->position;
  std::array<double, 3> v1 = orb->orbit_data(t)->velocity_ci();
  std::array<double, 3> v2 = orb->orbit_data(t + local_period)->velocity_ci();
  for(std::size_t i = 0; i < 3; ++i) {
    BOOST_CHECK_SMALL(p1[i] - p2[i], 0.1);
    BOOST_CHECK_SMALL(v1[i] - v2[i], 1e-4);
  }
  // Half way through the period we are on the opposite side, and the
  // radial velocity has flipped sign
  std::array<double, 3> p3 =
      orb->orbit_data(t + local_period / 2)->position_ci()->position;
  BOOST_CHECK(p1[0] * p3[0] + p1[1] * p3[1] + p1[2] * p3[2] < 0);
}

BOOST_AUTO_TEST_CASE(attitude)
{
  if(!SpiceHelper::spice_available())
    return;
  std::shared_ptr<SpiceKeplerOrbit> orb = orbit();
  // ci_look_vector includes velocity aberration (v / c about 2.5e-5)
  const double tol = 1e-4;
  Time t = t0 + 456.0;
  std::shared_ptr<OrbitData> od = orb->orbit_data(t);
  std::array<double, 3> p = od->position_ci()->position;
  std::array<double, 3> v = od->velocity_ci();
  // z axis of spacecraft points to nadir
  std::array<double, 3> z =
      od->ci_look_vector(ScLookVector(0, 0, 1)).look_vector;
  double r = norm3(p);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(z[i] + p[i] / r, tol);
  // x axis is in direction of velocity (to the extent it is perpendicular to z)
  std::array<double, 3> x =
      od->ci_look_vector(ScLookVector(1, 0, 0)).look_vector;
  BOOST_CHECK_CLOSE(norm3(x), 1.0, 1e-2);
  BOOST_CHECK_SMALL(x[0] * z[0] + x[1] * z[1] + x[2] * z[2], tol);
  BOOST_CHECK(x[0] * v[0] + x[1] * v[1] + x[2] * v[2] > 0.99 * norm3(v));
  // Right handed
  std::array<double, 3> y =
      od->ci_look_vector(ScLookVector(0, 1, 0)).look_vector;
  BOOST_CHECK_SMALL(y[0] - (z[1] * x[2] - z[2] * x[1]), tol);
  BOOST_CHECK_SMALL(y[1] - (z[2] * x[0] - z[0] * x[2]), tol);
  BOOST_CHECK_SMALL(y[2] - (z[0] * x[1] - z[1] * x[0]), tol);
  // Orbit data with derivative is the same as without
  std::shared_ptr<OrbitData> od2 = orb->orbit_data(TimeWithDerivative(t));
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(od2->position_ci()->position[i] - p[i], 1e-6);
}

BOOST_AUTO_TEST_CASE(oscelt_round_trip)
{
  if(!SpiceHelper::spice_available())
    return;
  std::shared_ptr<SpiceKeplerOrbit> orb = orbit();
  // Osculating elements calculated from the orbit data should give back
  // the elements that we started with.
  for(double dt : {0.0, 777.0}) {
    std::shared_ptr<OrbitData> od = orb->orbit_data(t0 + dt);
    blitz::Array<double, 1> e = SpiceKeplerOrbit::spice_oscelt(*od);
    BOOST_REQUIRE_EQUAL(e.rows(), 8);
    BOOST_CHECK_CLOSE(e(0), elem(0), 1e-7);
    BOOST_CHECK_CLOSE(e(1), elem(1), 1e-5);
    BOOST_CHECK_CLOSE(e(2), elem(2), 1e-7);
    BOOST_CHECK_CLOSE(e(3), elem(3), 1e-7);
    BOOST_CHECK_CLOSE(e(4), elem(4), 1e-5);
    // Epoch is where the elements apply, mean anomaly then is the one
    // after advancing from the elements epoch by dt
    BOOST_CHECK_SMALL(e(6) - dt, 1e-5);
    BOOST_CHECK_CLOSE(e(7), mu, 1e-9);
    double n = sqrt(mu / (a * a * a));
    BOOST_CHECK_CLOSE(e(5), elem(5) + n * dt, 1e-5);
  }
  // Conics gives state at a requested time, in km and km/s
  blitz::Array<double, 1> sv = SpiceKeplerOrbit::spice_conics(elem, t0);
  std::shared_ptr<OrbitData> od = orb->orbit_data(t0);
  for(int i = 0; i < 3; ++i) {
    BOOST_CHECK_CLOSE(sv(i) * 1000,
                      od->position_ci()->position[static_cast<std::size_t>(i)],
                      1e-8);
    BOOST_CHECK_CLOSE(sv(i + 3) * 1000,
                      od->velocity_ci()[static_cast<std::size_t>(i)], 1e-8);
  }
}

BOOST_AUTO_TEST_CASE(mu_from_kernel)
{
  if(!SpiceHelper::spice_available())
    return;
  // (The geocal kernel list has no GM values, so we can't check a value.)
  BOOST_CHECK_THROW(SpiceKeplerOrbit::mu("NO_SUCH_BODY_XYZ"), Exception);
}

BOOST_AUTO_TEST_CASE(print_and_serialization)
{
  if(!SpiceHelper::spice_available())
    return;
  std::shared_ptr<SpiceKeplerOrbit> orb = orbit();
  std::ostringstream os;
  os << *orb;
  BOOST_CHECK(os.str().contains("SpiceKeplerOrbit"));
  if(!have_serialize_supported())
    return;
  std::string d = serialize_write_string(orb);
  std::shared_ptr<SpiceKeplerOrbit> orbr =
      serialize_read_string<SpiceKeplerOrbit>(d);
  BOOST_CHECK_MATRIX_CLOSE_TOL(orbr->elements(), elem, 1e-12);
  BOOST_CHECK_SMALL(orbr->min_time() - orb->min_time(), 1e-6);
  BOOST_CHECK_SMALL(orbr->max_time() - orb->max_time(), 1e-6);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(orbr->orbit_data(t0 + 50)->position_ci()->position[i] -
                          orb->orbit_data(t0 + 50)->position_ci()->position[i],
                      1e-6);
}

BOOST_AUTO_TEST_CASE(time_range)
{
  // Bug hunt finding 42: orbit_data didn't check the time against
  // min_time and max_time (KeplerOrbit does).
  if(!SpiceHelper::spice_available())
    return;
  std::shared_ptr<SpiceKeplerOrbit> orb = orbit();
  BOOST_CHECK_NO_THROW(orb->orbit_data(orb->min_time()));
  BOOST_CHECK_NO_THROW(orb->orbit_data(orb->max_time()));
  BOOST_CHECK_THROW(orb->orbit_data(orb->min_time() - 10), Exception);
  BOOST_CHECK_THROW(orb->orbit_data(orb->max_time() + 10), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
