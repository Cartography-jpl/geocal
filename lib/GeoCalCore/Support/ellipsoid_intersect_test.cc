#include "unit_test_support.h"
#include "ellipsoid_intersect.h"
#include "constant.h"
#include "wgs84_constant.h"
#include "eci.h"
#include "eci_tod.h"
#include "eci_tod_burl.h"
#include "ecr.h"
#include "planet_coordinate.h"
#include "spice_helper.h"
#include <array>
#include <cmath>
#include <limits>
using namespace GeoCal;

// Phase 10 finding 9: the reference surface intersection returned NaN
// for a look that misses the surface, and a point behind the observer
// for a look pointing away from it.

// The suite name can't be the function's (it is a namespace).
BOOST_FIXTURE_TEST_SUITE(ellipsoid_intersect_check, GlobalFixture)

BOOST_AUTO_TEST_CASE(function)
{
  const double a = 2, b = 1;
  std::array<double, 3> p =
      ellipsoid_intersect({{5, 0, 0}}, {{-1, 0, 0}}, a, b, "Test");
  BOOST_CHECK_CLOSE(p[0], 2.0, 1e-12);
  BOOST_CHECK_SMALL(p[1], 1e-12);
  BOOST_CHECK_SMALL(p[2], 1e-12);
  p = ellipsoid_intersect({{0, 0, 5}}, {{0, 0, -3}}, a, b, "Test");
  BOOST_CHECK_SMALL(p[0], 1e-12);
  BOOST_CHECK_CLOSE(p[2], 1.0, 1e-12);
  // A miss
  BOOST_CHECK_THROW(ellipsoid_intersect({{5, 0, 0}}, {{0, 1, 0}}, a, b, "Test"),
                    ConvergenceFailure);
  // Pointing away, along a line that goes through the ellipsoid behind
  // the observer
  BOOST_CHECK_THROW(ellipsoid_intersect({{5, 0, 0}}, {{1, 0, 0}}, a, b, "Test"),
                    ConvergenceFailure);
  // A NaN look vector
  const double nan = std::numeric_limits<double>::quiet_NaN();
  BOOST_CHECK_THROW(
      ellipsoid_intersect({{5, 0, 0}}, {{nan, 0, 0}}, a, b, "Test"),
      ConvergenceFailure);
  // The message names the caller
  try {
    ellipsoid_intersect({{5, 0, 0}}, {{0, 1, 0}}, a, b, "Test");
  } catch(const ConvergenceFailure& e) {
    BOOST_CHECK(std::string(e.what()).contains(
        "Test::reference_surface_intersect_approximate"));
  }
  // From inside, the intersection behind the observer is returned, which
  // Dem::intersect uses (it asks for a surface above the aircraft).
  p = ellipsoid_intersect({{0.5, 0, 0}}, {{1, 0, 0}}, a, b, "Test");
  BOOST_CHECK_CLOSE(p[0], -2.0, 1e-12);
  p = ellipsoid_intersect({{0.5, 0, 0}}, {{-1, 0, 0}}, a, b, "Test");
  BOOST_CHECK_CLOSE(p[0], 2.0, 1e-12);
}

BOOST_AUTO_TEST_CASE(earth_frames)
{
  const double x = Constant::wgs84_a + 700000.0;
  const double h = 1000.0;
  Ecr ecr(x, 0, 0);
  BOOST_CHECK_CLOSE(ecr.reference_surface_intersect_approximate(
                           CartesianFixedLookVector(-1, 0, 0), h)
                        ->position[0],
                    Constant::wgs84_a + h, 1e-9);
  BOOST_CHECK_THROW(ecr.reference_surface_intersect_approximate(
                        CartesianFixedLookVector(0, 1, 0)),
                    ConvergenceFailure);
  BOOST_CHECK_THROW(ecr.reference_surface_intersect_approximate(
                        CartesianFixedLookVector(1, 0, 0)),
                    ConvergenceFailure);
  Eci eci(x, 0, 0);
  EciTod tod(x, 0, 0);
  EciTodBurl burl(x, 0, 0);
  for(const CartesianInertial* ci :
      std::array<const CartesianInertial*, 3>{&eci, &tod, &burl}) {
    BOOST_CHECK_CLOSE(ci->reference_surface_intersect_approximate(
                            CartesianInertialLookVector(-1, 0, 0), h)
                          ->position[0],
                      Constant::wgs84_a + h, 1e-9);
    BOOST_CHECK_THROW(ci->reference_surface_intersect_approximate(
                          CartesianInertialLookVector(0, 1, 0)),
                      ConvergenceFailure);
    BOOST_CHECK_THROW(ci->reference_surface_intersect_approximate(
                          CartesianInertialLookVector(1, 0, 0)),
                      ConvergenceFailure);
  }
}

BOOST_AUTO_TEST_CASE(planet_frames)
{
  if(!SpiceHelper::spice_available())
    return;
  int nc = PlanetConstant::MARS_NAIF_CODE;
  double x = PlanetConstant::a(nc) + 300000.0;
  PlanetFixed pf(x, 0, 0, nc);
  BOOST_CHECK_CLOSE(pf.reference_surface_intersect_approximate(
                          CartesianFixedLookVector(-1, 0, 0))
                        ->position[0],
                    PlanetConstant::a(nc), 1e-9);
  BOOST_CHECK_THROW(pf.reference_surface_intersect_approximate(
                        CartesianFixedLookVector(0, 1, 0)),
                    ConvergenceFailure);
  BOOST_CHECK_THROW(pf.reference_surface_intersect_approximate(
                        CartesianFixedLookVector(1, 0, 0)),
                    ConvergenceFailure);
  PlanetInertial pi(x, 0, 0, nc);
  BOOST_CHECK_CLOSE(pi.reference_surface_intersect_approximate(
                          CartesianInertialLookVector(-1, 0, 0))
                        ->position[0],
                    PlanetConstant::a(nc), 1e-9);
  BOOST_CHECK_THROW(pi.reference_surface_intersect_approximate(
                        CartesianInertialLookVector(0, 1, 0)),
                    ConvergenceFailure);
  BOOST_CHECK_THROW(pi.reference_surface_intersect_approximate(
                        CartesianInertialLookVector(1, 0, 0)),
                    ConvergenceFailure);
}

BOOST_AUTO_TEST_SUITE_END()
