#include "unit_test_support.h"
#include "eci_tod_burl.h"
#include "geocal_time.h"
#include "geodetic.h"
#include "ecr.h"
#include "wgs84_constant.h"
#include "geocal_build_config.h"
#include "eci.h"
#include <cmath>
#include <sstream>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(eci_tod_burl, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
#ifndef HAVE_CARTO
  return;
#endif
  boost::array<double, 3> p = {{10, 20, 30}};
  EciTodBurl e1(p);
  EciTodBurl e2(10, 20, 30);
  BOOST_CHECK(e1.position == p);
  BOOST_CHECK(e2.position == p);

  // This is from sc2rpc test.

  Time t = Time::time_acs(215077459.471879);
  EciTodBurl::delta_ut1 = 0.1128609;
  EciTodBurl eci_tod(3435100.496, 945571.538, -6053387.573);
  boost::shared_ptr<GroundCoordinate> gc(eci_tod.convert_to_cf(t));
  Ecr ecr_exp(2508132.035257665440440, 2530473.205708642024547,
              -6053387.572999999858439);
  BOOST_CHECK(distance(ecr_exp, *gc) < 0.01);
}

BOOST_AUTO_TEST_CASE(without_carto)
{
  // Without the carto library the conversions to the fixed frame can't be
  // done, and that gives an exception rather than garbage.
#ifdef HAVE_CARTO
  return;
#endif
  Time t = Time::time_acs(215077459.471879);
  EciTodBurl eci_tod(3435100.496, 945571.538, -6053387.573);
  double m[3][3];
  double m6[6][6];
  BOOST_CHECK_THROW(eci_tod.convert_to_cf(t), Exception);
  BOOST_CHECK_THROW(eci_tod.ci_to_cf(t, m), Exception);
  BOOST_CHECK_THROW(eci_tod.ci_to_cf_with_vel(t, m6), Exception);
}

BOOST_AUTO_TEST_CASE(surface_intersect_and_print)
{
  // Doesn't need the conversion to fixed frame.
  EciTodBurl above(0, 0, Constant::wgs84_b + 1e6);
  boost::array<double, 3> d = {{0, 0, -1}};
  boost::shared_ptr<CartesianInertial> p =
      above.reference_surface_intersect_approximate(
          CartesianInertialLookVector(d), 0);
  BOOST_CHECK_SMALL(p->position[0], 1e-6);
  BOOST_CHECK_SMALL(p->position[1], 1e-6);
  BOOST_CHECK_CLOSE(p->position[2], Constant::wgs84_b, 1e-9);
  EciTodBurl eq(Constant::wgs84_a + 5e5, 0, 0);
  d[0] = -1;
  d[2] = 0;
  p = eq.reference_surface_intersect_approximate(CartesianInertialLookVector(d),
                                                 100);
  BOOST_CHECK_CLOSE(p->position[0], Constant::wgs84_a + 100, 1e-9);
  std::ostringstream os;
  os << eq;
  BOOST_CHECK(os.str().find("EciTodBurl") != std::string::npos);
}

BOOST_AUTO_TEST_SUITE_END()
