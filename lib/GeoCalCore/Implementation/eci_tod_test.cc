#include "unit_test_support.h"
#include "eci_tod.h"
#include "geocal_time.h"
#include "geodetic.h"
#include "ecr.h"
#include "wgs84_constant.h"
#include "eci.h"
#include "geocal_matrix.h"
#include <cmath>
#include <sstream>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(eci_tod, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  boost::array<double, 3> p = {{10, 20, 30}};
  EciTod e1(p);
  EciTod e2(10, 20, 30);
  BOOST_CHECK(e1.position == p);
  BOOST_CHECK(e2.position == p);

  Geodetic g(10, 20, 10000);
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  boost::shared_ptr<CartesianInertial> e3 = g.convert_to_cf()->convert_to_ci(t);
  boost::array<double, 3> d = {{10.0, 11.0, 12.0}};
  CartesianInertialLookVector lv(d);
  boost::shared_ptr<CartesianInertial> e4 =
      e3->reference_surface_intersect_approximate(lv, 100);

  // Check that surface point is in the direction of the lv.

  d[0] = e4->position[0] - e3->position[0];
  d[1] = e4->position[1] - e3->position[1];
  d[2] = e4->position[2] - e3->position[2];
  CartesianInertialLookVector lv2(d);
  BOOST_CHECK_CLOSE(lv2.direction()[0], lv.direction()[0], 1e-2);
  BOOST_CHECK_CLOSE(lv2.direction()[1], lv.direction()[1], 1e-2);
  BOOST_CHECK_CLOSE(lv2.direction()[2], lv.direction()[2], 1e-2);

  // Check that height is near desired height.

  BOOST_CHECK(fabs(e4->convert_to_cf(t)->height_reference_surface() - 100) < 1);

  // This is from sc2rpc test.
  // Note that we get an answer that is about 7 meters different than
  // sc2rpc. My current guess is that SPICE has a better model for
  // nutation, precision, etc (i.e., I'm right and sc2rpc is wrong).
  // It is possible that there is something I'm not understanding and
  // the mistake is mine. For now, we'll accept this, but we'll come
  // back and fix this if it turns out I'm wrong.

  t = Time::time_acs(215077459.472);
  EciTod eci_tod(3435100.496, 945571.538, -6053387.573);
  boost::shared_ptr<GroundCoordinate> gc(eci_tod.convert_to_cf(t));
  Ecr ecr_exp(2508132.035257665440440, 2530473.205708642024547,
              -6053387.572999999858439);
  BOOST_CHECK(distance(ecr_exp, *gc) < 10);
  Ecr ecr(*gc);
  BOOST_CHECK_CLOSE(ecr.position[0], 2508131.6186824911, 1e-3);
  BOOST_CHECK_CLOSE(ecr.position[1], 2530480.4869565335, 1e-3);
  BOOST_CHECK_CLOSE(ecr.position[2], -6053384.7018460119, 1e-3);

  Eci eci(eci_tod.to_eci(t));
  EciTod eci_tod2(eci, t);
  boost::shared_ptr<GroundCoordinate> gc2(eci_tod2.convert_to_cf(t));
  BOOST_CHECK(distance(*gc, *gc2) < 0.01);
}

BOOST_AUTO_TEST_CASE(rotation_matrix)
{
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  EciTod e(3435100.496, 945571.538, -6053387.573);
  double m[3][3];
  e.ci_to_cf(t, m);
  // A rotation matrix: rows are orthonormal and the determinant is 1.
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 3; ++j) {
      double d = 0;
      for(int k = 0; k < 3; ++k)
        d += m[i][k] * m[j][k];
      BOOST_CHECK_SMALL(d - (i == j ? 1.0 : 0.0), 1e-12);
    }
  double det = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) -
               m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
               m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
  BOOST_CHECK_CLOSE(det, 1.0, 1e-10);
  // convert_to_cf is that matrix times the position
  boost::shared_ptr<CartesianFixed> cf = e.convert_to_cf(t);
  for(int i = 0; i < 3; ++i) {
    double v = 0;
    for(int j = 0; j < 3; ++j)
      v += m[i][j] * e.position[static_cast<std::size_t>(j)];
    BOOST_CHECK_CLOSE(cf->position[static_cast<std::size_t>(i)], v, 1e-8);
  }
  // Length is preserved
  BOOST_CHECK_CLOSE(norm(cf->position), norm(e.position), 1e-8);
}

BOOST_AUTO_TEST_CASE(with_velocity_matrix)
{
  // The 6x6 matrix has the 3x3 rotation on the diagonal blocks, nothing in
  // the upper right, and the time derivative of the rotation (from the Earth
  // rotating) in the lower left. Check the latter against finite differences.
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  EciTod e(1, 2, 3);
  double m[3][3];
  e.ci_to_cf(t, m);
  double m6[6][6];
  e.ci_to_cf_with_vel(t, m6);
  double dt = 0.5;
  double mp[3][3], mm[3][3];
  e.ci_to_cf(t + dt, mp);
  e.ci_to_cf(t - dt, mm);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 3; ++j) {
      BOOST_CHECK_SMALL(m6[i][j] - m[i][j], 1e-12);
      BOOST_CHECK_SMALL(m6[i + 3][j + 3] - m[i][j], 1e-12);
      BOOST_CHECK_SMALL(m6[i][j + 3], 1e-12);
      // Earth rotates at 7.29e-5 rad/s, so the derivative is at most that
      BOOST_CHECK_SMALL(m6[i + 3][j] - (mp[i][j] - mm[i][j]) / (2 * dt), 1e-9);
      BOOST_CHECK(fabs(m6[i + 3][j]) < 8e-5);
    }
}

BOOST_AUTO_TEST_CASE(conversions_round_trip)
{
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  Geodetic g(10, 20, 10000);
  Ecr ecr(g);
  // Construct from each of Ecr, GroundCoordinate, Eci, and go back.
  EciTod e1(ecr, t);
  EciTod e2(g, t);
  BOOST_CHECK(distance(*e1.convert_to_cf(t), ecr) < 1e-3);
  BOOST_CHECK(distance(*e2.convert_to_cf(t), ecr) < 1e-3);
  BOOST_CHECK_CLOSE(norm(e1.position), norm(ecr.position), 1e-8);
  Eci eci(ecr, t);
  EciTod e3(eci, t);
  BOOST_CHECK(distance(*e3.convert_to_cf(t), ecr) < 1e-3);
  // And back to J2000. The TOD and J2000 frames differ by precession and
  // nutation, about 0.04 degrees in 2003 (a few km at the Earth's surface).
  Eci eci2 = e3.to_eci(t);
  BOOST_CHECK_CLOSE(eci2.position[0], eci.position[0], 1e-8);
  BOOST_CHECK_CLOSE(eci2.position[1], eci.position[1], 1e-8);
  BOOST_CHECK_CLOSE(eci2.position[2], eci.position[2], 1e-8);
  double sep = sqrt(pow(e3.position[0] - eci.position[0], 2) +
                    pow(e3.position[1] - eci.position[1], 2) +
                    pow(e3.position[2] - eci.position[2], 2));
  BOOST_CHECK(sep > 100 && sep < 50000);
}

BOOST_AUTO_TEST_CASE(surface_intersect_hand_calculation)
{
  // Looking straight down the z axis from above the pole hits the pole
  // height above the ellipsoid.
  EciTod above(0, 0, Constant::wgs84_b + 1e6);
  boost::array<double, 3> d = {{0, 0, -1}};
  boost::shared_ptr<CartesianInertial> p =
      above.reference_surface_intersect_approximate(
          CartesianInertialLookVector(d), 0);
  BOOST_CHECK_SMALL(p->position[0], 1e-6);
  BOOST_CHECK_SMALL(p->position[1], 1e-6);
  BOOST_CHECK_CLOSE(p->position[2], Constant::wgs84_b, 1e-9);
  // At a height, looking down x axis from the equator
  EciTod eq(Constant::wgs84_a + 5e5, 0, 0);
  d[0] = -1;
  d[2] = 0;
  p = eq.reference_surface_intersect_approximate(CartesianInertialLookVector(d),
                                                 100);
  BOOST_CHECK_CLOSE(p->position[0], Constant::wgs84_a + 100, 1e-9);
  BOOST_CHECK_SMALL(p->position[1], 1e-6);
  std::ostringstream os;
  os << eq;
  BOOST_CHECK(os.str().contains("EciTod"));
}

BOOST_AUTO_TEST_SUITE_END()
