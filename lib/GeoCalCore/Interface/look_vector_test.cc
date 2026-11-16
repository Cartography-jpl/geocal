#include "unit_test_support.h"
#include <memory>
#include <numbers>
#include "look_vector.h"
#include "geocal_time.h"
#include "geodetic.h"
#include "derivative_test_support.h"
#include "ecr.h"
#include <cmath>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(look_vector, GlobalFixture)

BOOST_AUTO_TEST_CASE(sc_look_vector)
{
  std::array<double, 3> d = {{10.0, 0.0, 0.0}};
  ScLookVector lv(d);
  BOOST_CHECK_CLOSE(lv.length(), 10.0, 1e-4);
  BOOST_CHECK_CLOSE(lv.direction()[0], 1.0, 1e-4);
  BOOST_CHECK_CLOSE(lv.direction()[1], 0.0, 1e-4);
  BOOST_CHECK_CLOSE(lv.direction()[2], 0.0, 1e-4);
  BOOST_CHECK_EQUAL(lv.print_to_string(),
                    "Look vector in spacecraft coordinates: \n  dir:    (1, 0, "
                    "0)\n  length: 10 m\n");
}

BOOST_AUTO_TEST_CASE(solar_angle)
{
  Time t = Time::parse_time("1996-07-03T04:13:57.987654Z") + 10;
  Geodetic p(50, 60, 1);
  LnLookVector ln = LnLookVector::solar_look_vector(t, p);
  // The results are from an old unit test in MSPI code. We don't
  // expect this to exactly match because the MSPI code used the SDP
  // toolkit. But should be close.
  BOOST_CHECK_CLOSE(ln.view_zenith(), 9.06966388e-01 * Constant::rad_to_deg,
                    0.1);
  BOOST_CHECK_CLOSE(ln.view_azimuth(), 4.87556601e+00 * Constant::rad_to_deg,
                    0.1);
}

BOOST_AUTO_TEST_CASE(cartesian_inertial_look_vector)
{
  std::array<double, 3> d = {{10.0, 0.0, 0.0}};
  CartesianInertialLookVector lv(d);
  BOOST_CHECK_CLOSE(lv.length(), 10.0, 1e-4);
  BOOST_CHECK_CLOSE(lv.direction()[0], 1.0, 1e-4);
  BOOST_CHECK_CLOSE(lv.direction()[1], 0.0, 1e-4);
  BOOST_CHECK_CLOSE(lv.direction()[2], 0.0, 1e-4);
  BOOST_CHECK_EQUAL(lv.print_to_string(),
                    "Look vector in Cartesian inertial coordinates: \n  dir:   "
                    " (1, 0, 0)\n  length: 10 m\n");
}

BOOST_AUTO_TEST_CASE(cartesian_fixed_look_vector)
{
  std::array<double, 3> d = {{10.0, 0.0, 0.0}};
  CartesianFixedLookVector lv(d);
  BOOST_CHECK_CLOSE(lv.length(), 10.0, 1e-4);
  BOOST_CHECK_CLOSE(lv.direction()[0], 1.0, 1e-4);
  BOOST_CHECK_CLOSE(lv.direction()[1], 0.0, 1e-4);
  BOOST_CHECK_CLOSE(lv.direction()[2], 0.0, 1e-4);
  BOOST_CHECK_EQUAL(lv.print_to_string(),
                    "Look vector in Cartesian fixed coordinates: \n  dir:    "
                    "(1, 0, 0)\n  length: 10 m\n");
}

namespace {
using AD = AutoDerivative<double>;
using ADV = std::vector<AD>;
}

BOOST_AUTO_TEST_CASE(print_all)
{
  // Each look vector prints a description of the frame, direction, and
  // length.
  struct Case {
    std::string text;
    std::string actual;
  };
  AD x(2.0, 0, 1), z(0.0);
  std::vector<Case> cases = {
      {.text = "Look vector in spacecraft coordinates",
       .actual = ScLookVector(2.0, 0, 0).print_to_string()},
      {.text = "Look vector in spacecraft coordinates",
       .actual = ScLookVectorWithDerivative(x, z, z).print_to_string()},
      {.text = "Look vector in Cartesian inertial coordinates",
       .actual = CartesianInertialLookVector(2.0, 0, 0).print_to_string()},
      {.text = "Look vector in Cartesian inertial coordinates",
       .actual = CartesianInertialLookVectorWithDerivative(x, z, z)
                     .print_to_string()},
      {.text = "Look vector in Cartesian fixed coordinates",
       .actual = CartesianFixedLookVector(2.0, 0, 0).print_to_string()},
      {.text = "Look vector in Cartesian fixed coordinates",
       .actual =
           CartesianFixedLookVectorWithDerivative(x, z, z).print_to_string()},
      {.text = "Look vector in local north coordinates",
       .actual = LnLookVector(2.0, 0, 0).print_to_string()},
      {.text = "Look vector in local north coordinates",
       .actual = LnLookVectorWithDerivative(x, z, z).print_to_string()},
      {.text = "Look vector in Detector Coordinate System coordinates",
       .actual = DcsLookVector(2.0, 0, 0).print_to_string()},
      {.text = "Look vector in Detector Coordinate System coordinates",
       .actual = DcsLookVectorWithDerivative(x, z, z).print_to_string()}};
  for(auto& c : cases) {
    BOOST_CHECK_MESSAGE(c.actual.starts_with(c.text), c.actual);
    if(c.actual.contains("AutoDerivative")) {
      // The with derivative versions print the value and gradient
      BOOST_CHECK_MESSAGE(c.actual.contains("Value: 2"), c.actual);
      BOOST_CHECK_MESSAGE(c.actual.contains("Gradient"), c.actual);
    } else {
      BOOST_CHECK_MESSAGE(c.actual.contains("length: 2 m"), c.actual);
      BOOST_CHECK_MESSAGE(c.actual.contains("dir:    (1, 0, 0)"), c.actual);
    }
  }
}

BOOST_AUTO_TEST_CASE(look_vector_derivative)
{
  // Length and direction of a look vector with derivatives, with respect
  // to the 3 components, against finite differences.
  std::vector<double> p;
  p.push_back(3.0);
  p.push_back(-4.0);
  p.push_back(12.0);
  BOOST_CHECK(
      check_derivative(
          [](const ADV& v) {
            return ScLookVectorWithDerivative(v[0], v[1], v[2]).length();
          },
          p, 1e-6, 1e-6, "Sc length") > 0.1);
  for(int i = 0; i < 3; ++i) {
    check_derivative(
        [i](const ADV& v) {
          return ScLookVectorWithDerivative(v[0], v[1], v[2])
              .direction()[static_cast<std::size_t>(i)];
        },
        p, 1e-6, 1e-6, "Sc direction");
    check_derivative(
        [i](const ADV& v) {
          return CartesianFixedLookVectorWithDerivative(v[0], v[1], v[2])
              .direction()[static_cast<std::size_t>(i)];
        },
        p, 1e-6, 1e-6, "Cf direction");
    check_derivative(
        [i](const ADV& v) {
          return CartesianInertialLookVectorWithDerivative(v[0], v[1], v[2])
              .direction()[static_cast<std::size_t>(i)];
        },
        p, 1e-6, 1e-6, "Ci direction");
    check_derivative(
        [i](const ADV& v) {
          return DcsLookVectorWithDerivative(v[0], v[1], v[2])
              .direction()[static_cast<std::size_t>(i)];
        },
        p, 1e-6, 1e-6, "Dcs direction");
  }
  // Hand calculation, 3 4 12 has length 13
  ScLookVectorWithDerivative lv(AD(3.0, 0, 3), AD(-4.0, 1, 3), AD(12.0, 2, 3));
  BOOST_CHECK_CLOSE(lv.length().value(), 13.0, 1e-10);
  BOOST_CHECK_CLOSE(lv.length().gradient()(2), 12.0 / 13.0, 1e-10);
  // Quaternion construction and access
  boost::math::quaternion<AD> q = lv.look_quaternion();
  BOOST_CHECK_EQUAL(q.R_component_1().value(), 0.0);
  BOOST_CHECK_EQUAL(q.R_component_3().value(), -4.0);
  ScLookVectorWithDerivative lv2(q);
  BOOST_CHECK_EQUAL(lv2.look_vector[2].value(), 12.0);
  BOOST_CHECK_EQUAL(lv2.look_vector[2].gradient()(2), 1.0);
  // Construct from the non-derivative version
  ScLookVectorWithDerivative lv3(ScLookVector(1.0, 2.0, 3.0));
  BOOST_CHECK(lv3.look_vector[1].is_constant());
  BOOST_CHECK_EQUAL(lv3.look_vector[1].value(), 2.0);
  // Array constructors
  std::array<AD, 3> arr = {{AD(1.0), AD(2.0), AD(2.0)}};
  BOOST_CHECK_CLOSE(
      CartesianFixedLookVectorWithDerivative(arr).length().value(), 3.0, 1e-10);
  BOOST_CHECK_CLOSE(
      CartesianInertialLookVectorWithDerivative(arr).length().value(), 3.0,
      1e-10);
  BOOST_CHECK_CLOSE(LnLookVectorWithDerivative(arr).length().value(), 3.0,
                    1e-10);
  BOOST_CHECK_CLOSE(DcsLookVectorWithDerivative(arr).length().value(), 3.0,
                    1e-10);
  BOOST_CHECK_CLOSE(ScLookVectorWithDerivative(arr).length().value(), 3.0,
                    1e-10);
  boost::math::quaternion<AD> qa(0.0, AD(1.0), AD(2.0), AD(2.0));
  BOOST_CHECK_CLOSE(CartesianFixedLookVectorWithDerivative(qa).length().value(),
                    3.0, 1e-10);
  BOOST_CHECK_CLOSE(
      CartesianInertialLookVectorWithDerivative(qa).length().value(), 3.0,
      1e-10);
  BOOST_CHECK_CLOSE(LnLookVectorWithDerivative(qa).length().value(), 3.0,
                    1e-10);
  BOOST_CHECK_CLOSE(DcsLookVectorWithDerivative(qa).length().value(), 3.0,
                    1e-10);
  // Setting the look vector from a quaternion
  ScLookVector slv;
  slv.look_quaternion(boost::math::quaternion<double>(0.0, 1.0, 2.0, 2.0));
  BOOST_CHECK_CLOSE(slv.length(), 3.0, 1e-10);
}

BOOST_AUTO_TEST_CASE(field_angle)
{
  // A look vector at an x field angle of 10 degrees and y of -5 degrees
  ScLookVector lv = ScLookVector::create_from_field_angle(10.0, -5.0);
  BOOST_CHECK_CLOSE(lv.look_vector[2], 1.0, 1e-10);
  BOOST_CHECK_CLOSE(lv.look_vector[0], std::tan(10.0 * std::numbers::pi / 180),
                    1e-8);
  BOOST_CHECK_CLOSE(lv.look_vector[1], std::tan(-5.0 * std::numbers::pi / 180),
                    1e-8);
  double fx, fy;
  lv.field_angle(fx, fy);
  BOOST_CHECK_CLOSE(fx, 10.0, 1e-8);
  BOOST_CHECK_CLOSE(fy, -5.0, 1e-8);
  // Straight down has zero field angle
  ScLookVector(0, 0, 5).field_angle(fx, fy);
  BOOST_CHECK_SMALL(fx, 1e-12);
  BOOST_CHECK_SMALL(fy, 1e-12);
  // Looking 45 degrees in x
  ScLookVector(3, 0, 3).field_angle(fx, fy);
  BOOST_CHECK_CLOSE(fx, 45.0, 1e-8);
}

BOOST_AUTO_TEST_CASE(local_north)
{
  // At latitude 0, longitude 0 the local up is the earth x axis, east is
  // y and north is z, so we can work out by hand the conversions.
  Geodetic g0(0, 0, 0);
  CartesianFixedLookVector up(1, 0, 0);
  LnLookVector ln = LnLookVector(up, g0);
  BOOST_CHECK_SMALL(ln.look_vector[0], 1e-12);
  BOOST_CHECK_SMALL(ln.look_vector[1], 1e-12);
  BOOST_CHECK_CLOSE(ln.look_vector[2], 1.0, 1e-10);
  CartesianFixedLookVector north(0, 0, 1);
  LnLookVector lnn(north, g0);
  BOOST_CHECK_SMALL(lnn.look_vector[0], 1e-12);
  BOOST_CHECK_CLOSE(lnn.look_vector[1], 1.0, 1e-10);
  CartesianFixedLookVector east(0, 1, 0);
  LnLookVector lne(east, g0);
  BOOST_CHECK_CLOSE(lne.look_vector[0], 1.0, 1e-10);
  // At longitude 90, up is the earth y axis, and east is -x
  Geodetic g90(0, 90, 0);
  LnLookVector up90(CartesianFixedLookVector(0, 1, 0), g90);
  BOOST_CHECK_CLOSE(up90.look_vector[2], 1.0, 1e-10);
  LnLookVector east90(CartesianFixedLookVector(-1, 0, 0), g90);
  BOOST_CHECK_CLOSE(east90.look_vector[0], 1.0, 1e-10);
  // View zenith and azimuth. A look vector going straight down is
  // coming from a sensor straight above: zenith 0.
  LnLookVector down(0, 0, -1);
  BOOST_CHECK_CLOSE(down.view_zenith(), 180.0, 1e-8);
  LnLookVector toward_up(0, 0, 1);
  BOOST_CHECK_SMALL(toward_up.view_zenith(), 1e-6);
  // A look vector pointing horizontally to the north means the sensor is
  // to the south (azimuth 180); pointing east, sensor to the west (270)
  LnLookVector horiz_n(0, 1, 0);
  BOOST_CHECK_CLOSE(horiz_n.view_zenith(), 90.0, 1e-8);
  BOOST_CHECK_CLOSE(horiz_n.view_azimuth(), 180.0 + 0.0, 1e-8);
  LnLookVector horiz_e(1, 0, 0);
  BOOST_CHECK_CLOSE(horiz_e.view_azimuth(), 270.0, 1e-8);
  // Round trip through to_cf at a general point
  Geodetic g(35.0, -118.0, 100.0);
  CartesianFixedLookVector cf(1000.0, -2000.0, 3000.0);
  LnLookVector lnr(cf, g);
  CartesianFixedLookVector cf2 = lnr.to_cf(g);
  BOOST_CHECK_CLOSE(cf2.look_vector[0], 1000.0, 1e-8);
  BOOST_CHECK_CLOSE(cf2.look_vector[1], -2000.0, 1e-8);
  BOOST_CHECK_CLOSE(cf2.look_vector[2], 3000.0, 1e-8);
  BOOST_CHECK_CLOSE(lnr.length(), cf.length(), 1e-10);
  // Local up at this point agrees with the geodetic normal: the up
  // component of the vector along the geodetic normal is its length
  Ecr e1(g);
  Geodetic g_up(35.0, -118.0, 101.0);
  CartesianFixedLookVector along_up(e1, Ecr(g_up));
  LnLookVector lnu(along_up, g);
  BOOST_CHECK_CLOSE(lnu.look_vector[2], 1.0, 1e-4);
  BOOST_CHECK_SMALL(lnu.look_vector[0], 1e-4);
  BOOST_CHECK_SMALL(lnu.look_vector[1], 1e-4);
  // Derivative versions: same values, and derivative of zenith and azimuth
  // against finite differences
  std::vector<double> p;
  p.push_back(1000.0);
  p.push_back(-2000.0);
  p.push_back(3000.0);
  auto zen = [&g](const ADV& v) {
    return LnLookVectorWithDerivative(
               CartesianFixedLookVectorWithDerivative(v[0], v[1], v[2]), g)
        .view_zenith();
  };
  auto azi = [&g](const ADV& v) {
    return LnLookVectorWithDerivative(
               CartesianFixedLookVectorWithDerivative(v[0], v[1], v[2]), g)
        .view_azimuth();
  };
  BOOST_CHECK(check_derivative(zen, p, 1e-6, 1e-6, "zenith") > 1e-6);
  BOOST_CHECK(check_derivative(azi, p, 1e-6, 1e-6, "azimuth") > 1e-6);
  ADV pv;
  for(int i = 0; i < 3; ++i)
    pv.emplace_back(p[static_cast<std::size_t>(i)], i, 3);
  BOOST_CHECK_CLOSE(zen(pv).value(), lnr.view_zenith(), 1e-8);
  BOOST_CHECK_CLOSE(azi(pv).value(), lnr.view_azimuth(), 1e-8);
  // to_cf of the derivative version round trips
  LnLookVectorWithDerivative lnd(
      CartesianFixedLookVectorWithDerivative(pv[0], pv[1], pv[2]), g);
  CartesianFixedLookVectorWithDerivative cfd = lnd.to_cf(g);
  for(int i = 0; i < 3; ++i) {
    BOOST_CHECK_CLOSE(cfd.look_vector[static_cast<std::size_t>(i)].value(),
                      p[static_cast<std::size_t>(i)], 1e-8);
    for(int j = 0; j < 3; ++j)
      BOOST_CHECK_SMALL(
          cfd.look_vector[static_cast<std::size_t>(i)].gradient()(j) -
              (i == j ? 1.0 : 0.0),
          1e-10);
  }
}

BOOST_AUTO_TEST_CASE(cartesian_fixed_from_points)
{
  // Look vector between points is the difference of positions
  Ecr from(1000, 2000, 3000);
  Ecr to(1500, 1000, 3300);
  CartesianFixedLookVector lv(from, to);
  BOOST_CHECK_CLOSE(lv.look_vector[0], 500.0, 1e-10);
  BOOST_CHECK_CLOSE(lv.look_vector[1], -1000.0, 1e-10);
  BOOST_CHECK_CLOSE(lv.look_vector[2], 300.0, 1e-10);
  // And does the conversion to cartesian fixed for other types of
  // ground coordinate
  Geodetic g1(10, 20, 30);
  Geodetic g2(10.001, 20, 30);
  CartesianFixedLookVector lv2(g1, g2);
  // 0.001 degree of latitude is about 110.6 m, north
  BOOST_CHECK(lv2.length() > 110.0 && lv2.length() < 111.5);
  LnLookVector ln(lv2, g1);
  BOOST_CHECK_SMALL(ln.look_vector[0], 1e-3);
  BOOST_CHECK(ln.look_vector[1] > 110.0);
}

BOOST_AUTO_TEST_CASE(serialization_sclv)
{
  if(!have_serialize_supported())
    return;

  std::array<double, 3> dv = {{10.0, 0.0, 0.0}};
  std::shared_ptr<ScLookVector> lv = std::make_shared<ScLookVector>(dv);
  std::string d = serialize_write_string(lv);
  if(false)
    std::cerr << d;
  std::shared_ptr<ScLookVector> lvr = serialize_read_string<ScLookVector>(d);
  BOOST_CHECK_CLOSE(lvr->length(), 10.0, 1e-4);
  BOOST_CHECK_CLOSE(lvr->direction()[0], 1.0, 1e-4);
  BOOST_CHECK_CLOSE(lvr->direction()[1], 0.0, 1e-4);
  BOOST_CHECK_CLOSE(lvr->direction()[2], 0.0, 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization_cilv)
{
  if(!have_serialize_supported())
    return;

  std::array<double, 3> dv = {{10.0, 0.0, 0.0}};
  std::shared_ptr<CartesianInertialLookVector> lv =
      std::make_shared<CartesianInertialLookVector>(dv);
  std::string d = serialize_write_string(lv);
  if(false)
    std::cerr << d;
  std::shared_ptr<CartesianInertialLookVector> lvr =
      serialize_read_string<CartesianInertialLookVector>(d);
  BOOST_CHECK_CLOSE(lvr->length(), 10.0, 1e-4);
  BOOST_CHECK_CLOSE(lvr->direction()[0], 1.0, 1e-4);
  BOOST_CHECK_CLOSE(lvr->direction()[1], 0.0, 1e-4);
  BOOST_CHECK_CLOSE(lvr->direction()[2], 0.0, 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization_cflv)
{
  if(!have_serialize_supported())
    return;

  std::array<double, 3> dv = {{10.0, 0.0, 0.0}};
  std::shared_ptr<CartesianFixedLookVector> lv =
      std::make_shared<CartesianFixedLookVector>(dv);
  std::string d = serialize_write_string(lv);
  if(false)
    std::cerr << d;
  std::shared_ptr<CartesianFixedLookVector> lvr =
      serialize_read_string<CartesianFixedLookVector>(d);
  BOOST_CHECK_CLOSE(lvr->length(), 10.0, 1e-4);
  BOOST_CHECK_CLOSE(lvr->direction()[0], 1.0, 1e-4);
  BOOST_CHECK_CLOSE(lvr->direction()[1], 0.0, 1e-4);
  BOOST_CHECK_CLOSE(lvr->direction()[2], 0.0, 1e-4);
}

BOOST_AUTO_TEST_SUITE_END()
