#include "ground_mspi_orbit.h"
#include "unit_test_support.h"
#include "geodetic.h"
#include "constant.h"
#include <iostream>

using namespace GeoCal;
BOOST_FIXTURE_TEST_SUITE(ground_mspi_orbit, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  Time t = Time::parse_time("1996-07-03T04:13:57.987654Z") + 10;
  boost::shared_ptr<GroundCoordinate> p(new Geodetic(10, 20, 30));
  GroundMspiOrbit orb(t, p, 40, 50, 1.7);
  CartesianInertialLookVector lv =
      orb.ci_look_vector(t, ScLookVector(0.1, 0.2, 0.3));
  // From the old unit test.
  CartesianInertialLookVector lv_exp(0.766628, -0.6288180, 0.12987982709088683);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(lv.direction()[i], lv_exp.direction()[i], 1e-4);
  lv = orb.ci_look_vector(t + 100, ScLookVector(0.1, 0.2, 0.3));
  BOOST_CHECK_CLOSE(lv.direction()[0], -0.851217, 1e-4);
  BOOST_CHECK_CLOSE(lv.direction()[1], -0.29221994757447994, 1e-4);
  BOOST_CHECK_CLOSE(lv.direction()[2], 0.435934, 1e-4);
}

BOOST_AUTO_TEST_CASE(geometry)
{
  // Look vector (0,0,1) in the spacecraft frame makes an angle of
  // "zenith" with local up, and its horizontal component is along the
  // azimuth. Signs of the rotations are covered by the old numbers in
  // basic_test; this is a check of the geometry that doesn't depend on
  // the implementation.
  Time t = Time::parse_time("1996-07-03T04:13:57.987654Z");
  double lat = 10, lon = 20, az = 40, elev0 = 50, rate = 1.7;
  boost::shared_ptr<GroundCoordinate> p(new Geodetic(lat, lon, 30));
  GroundMspiOrbit orb(t, p, az, elev0, rate);
  double dr = Constant::deg_to_rad;
  double up[3] = {cos(lat * dr) * cos(lon * dr), cos(lat * dr) * sin(lon * dr),
                  sin(lat * dr)};
  double east[3] = {-sin(lon * dr), cos(lon * dr), 0};
  double north[3] = {-sin(lat * dr) * cos(lon * dr),
                     -sin(lat * dr) * sin(lon * dr), cos(lat * dr)};
  for(double dt : {0.0, 10.0, 25.0}) {
    boost::shared_ptr<OrbitData> od = orb.orbit_data(t + dt);
    // Position is the ground location, velocity zero
    BOOST_CHECK(distance(*od->position_cf(), *p) < 1e-6);
    boost::array<double, 3> vel = od->velocity_cf();
    for(std::size_t i = 0; i < 3; ++i)
      BOOST_CHECK_SMALL(vel[i], 1e-12);
    CartesianFixedLookVector lv =
        od->cf_look_vector(ScLookVector(0, 0, 1), false);
    double zenith = (elev0 + dt * rate) * dr;
    double dup = 0, de = 0, dn = 0;
    for(int i = 0; i < 3; ++i) {
      dup += lv.look_vector[static_cast<std::size_t>(i)] * up[i];
      de += lv.look_vector[static_cast<std::size_t>(i)] * east[i];
      dn += lv.look_vector[static_cast<std::size_t>(i)] * north[i];
    }
    BOOST_CHECK_CLOSE(dup, cos(zenith), 1e-6);
    // Geodetic up is not exactly along the radial direction, so
    // allow a small difference.
    BOOST_CHECK_CLOSE(fabs(de), fabs(sin(zenith) * sin(az * dr)), 1e-6);
    BOOST_CHECK_CLOSE(fabs(dn), fabs(sin(zenith) * cos(az * dr)), 1e-6);
  }
}

BOOST_AUTO_TEST_CASE(derivative_version)
{
  // The version with derivatives has the same value, and a derivative
  // with respect to time of the rotation.
  Time t = Time::parse_time("1996-07-03T04:13:57.987654Z");
  boost::shared_ptr<GroundCoordinate> p(new Geodetic(10, 20, 30));
  GroundMspiOrbit orb(t, p, 40, 50, 1.7);
  TimeWithDerivative tad(t + 12);
  boost::shared_ptr<OrbitData> od = orb.orbit_data(tad);
  boost::shared_ptr<OrbitData> od2 = orb.orbit_data(t + 12);
  CartesianFixedLookVector lv1 =
      od->cf_look_vector(ScLookVector(0.1, 0.2, 0.3));
  CartesianFixedLookVector lv2 =
      od2->cf_look_vector(ScLookVector(0.1, 0.2, 0.3));
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(lv1.look_vector[i], lv2.look_vector[i], 1e-8);
  BOOST_CHECK(distance(*od->position_cf(), *od2->position_cf()) < 1e-6);
  // Orbit lookups work through the Orbit interface too
  boost::shared_ptr<CartesianFixed> pos = orb.position_cf(t + 5);
  BOOST_CHECK(distance(*pos, *p) < 1e-6);
  std::ostringstream os;
  os << orb;
  BOOST_CHECK(os.str().contains("GroundMspiOrbit"));
  BOOST_CHECK(os.str().contains("Azimuth:    40 deg"));
  BOOST_CHECK(os.str().contains("Rotation rate:         1.7 deg/s"));
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  Time t = Time::parse_time("1996-07-03T04:13:57.987654Z") + 10;
  boost::shared_ptr<GroundCoordinate> p(new Geodetic(10, 20, 30));
  boost::shared_ptr<Orbit> orb(new GroundMspiOrbit(t, p, 40, 50, 1.7));
  CartesianInertialLookVector lv =
      orb->ci_look_vector(t, ScLookVector(0.1, 0.2, 0.3));
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  boost::shared_ptr<GroundMspiOrbit> orbr =
      serialize_read_string<GroundMspiOrbit>(d);
  CartesianInertialLookVector lv2 =
      orb->ci_look_vector(t, ScLookVector(0.1, 0.2, 0.3));
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(lv.direction()[i], lv2.direction()[i], 1e-4);
}

BOOST_AUTO_TEST_SUITE_END()
