#include "unit_test_support.h"
#include "aircraft_orbit_data.h"
#include "ecr.h"
#include "constant.h"
#include <array>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(aircraft_orbit_data, GlobalFixture)
BOOST_AUTO_TEST_CASE(aircraft_orbit_data)
{
  // Check a few simple cases to see if we are calculating body_to_ecr
  // correctly.
  // At latitude 0, longitude 0 body z points in -x direction, body, x
  // points in +z direction, y in +y direction.

  std::array<double, 3> vel_fixed = {{0.0, 0.0, 0.0}};
  AircraftOrbitData r(Time::time_pgs(100.0), Geodetic(0, 0, 100), vel_fixed,
                      0.0, 0.0, 0.0);
  using quat = boost::math::quaternion<double>;
  ScLookVector body_x(1, 0, 0);
  ScLookVector body_y(0, 1, 0);
  ScLookVector body_z(0, 0, 1);
  CartesianFixedLookVector ecr_bx, ecr_by, ecr_bz;
  ecr_bx = r.cf_look_vector(body_x);
  ecr_by = r.cf_look_vector(body_y);
  ecr_bz = r.cf_look_vector(body_z);
  BOOST_CHECK(l1(ecr_bx.look_quaternion() - quat(0, 0, 0, 1)) < 1e-8);
  BOOST_CHECK(l1(ecr_by.look_quaternion() - quat(0, 0, 1, 0)) < 1e-8);
  BOOST_CHECK(l1(ecr_bz.look_quaternion() - quat(0, -1, 0, 0)) < 1e-8);

  // With true heading = 180, x and y should change sign
  AircraftOrbitData r2(Time::time_pgs(100.0), Geodetic(0, 0, 100), vel_fixed,
                       0.0, 0.0, 180.0);
  ecr_bx = r2.cf_look_vector(body_x);
  ecr_by = r2.cf_look_vector(body_y);
  ecr_bz = r2.cf_look_vector(body_z);
  BOOST_CHECK(l1(ecr_bx.look_quaternion() - quat(0, 0, 0, -1)) < 1e-8);
  BOOST_CHECK(l1(ecr_by.look_quaternion() - quat(0, 0, -1, 0)) < 1e-8);
  BOOST_CHECK(l1(ecr_bz.look_quaternion() - quat(0, -1, 0, 0)) < 1e-8);

  // Check true heading = 90
  AircraftOrbitData r3(Time::time_pgs(100.0), Geodetic(0, 0, 100), vel_fixed,
                       0.0, 0.0, 90.0);
  ecr_bx = r3.cf_look_vector(body_x);
  ecr_by = r3.cf_look_vector(body_y);
  ecr_bz = r3.cf_look_vector(body_z);
  BOOST_CHECK(l1(ecr_bx.look_quaternion() - quat(0, 0, 1, 0)) < 1e-8);
  BOOST_CHECK(l1(ecr_by.look_quaternion() - quat(0, 0, 0, -1)) < 1e-8);
  BOOST_CHECK(l1(ecr_bz.look_quaternion() - quat(0, -1, 0, 0)) < 1e-8);

  // Roll of 90 rotates z and y
  AircraftOrbitData r4(Time::time_pgs(100.0), Geodetic(0, 0, 100), vel_fixed,
                       90.0, 0.0, 0.0);
  ecr_bx = r4.cf_look_vector(body_x);
  ecr_by = r4.cf_look_vector(body_y);
  ecr_bz = r4.cf_look_vector(body_z);
  BOOST_CHECK(l1(ecr_bx.look_quaternion() - quat(0, 0, 0, 1)) < 1e-8);
  BOOST_CHECK(l1(ecr_by.look_quaternion() - quat(0, -1, 0, 0)) < 1e-8);
  BOOST_CHECK(l1(ecr_bz.look_quaternion() - quat(0, 0, -1, 0)) < 1e-8);

  // Pitch of 90 rotates x and z
  AircraftOrbitData r5(Time::time_pgs(100.0), Geodetic(0, 0, 100), vel_fixed,
                       0.0, 90.0, 0.0);
  ecr_bx = r5.cf_look_vector(body_x);
  ecr_by = r5.cf_look_vector(body_y);
  ecr_bz = r5.cf_look_vector(body_z);
  BOOST_CHECK(l1(ecr_bx.look_quaternion() - quat(0, 1, 0, 0)) < 1e-8);
  BOOST_CHECK(l1(ecr_by.look_quaternion() - quat(0, 0, 1, 0)) < 1e-8);
  BOOST_CHECK(l1(ecr_bz.look_quaternion() - quat(0, 0, 0, 1)) < 1e-8);
}

BOOST_AUTO_TEST_CASE(aircraft_orbit_data_conversion)
{
  std::array<double, 3> vel_fixed = {{100.0, 200.0, 300.0}};
  std::shared_ptr<QuaternionOrbitData> od1(
      new AircraftOrbitData(Time::time_pgs(100.0), Geodetic(30, 40, 100),
                            vel_fixed, 5.0, 10.0, 20.0));
  AircraftOrbitData od2(*od1);
  BOOST_CHECK(distance(Geodetic(30, 40, 100), od2.position_geodetic()) < 0.1);
  BOOST_CHECK_CLOSE(od2.roll(), 5, 1e-8);
  BOOST_CHECK_CLOSE(od2.pitch(), 10, 1e-8);
  BOOST_CHECK_CLOSE(od2.heading(), 20, 1e-8);
}

BOOST_AUTO_TEST_CASE(aircraft_orbit_data_conversion2)
{
  std::array<double, 3> hpr = {-1.4639910e+02, 1.6479492e-02, -6.2622070e-01};
  std::array<double, 3> vel_fixed = {{100.0, 200.0, 300.0}};
  std::shared_ptr<QuaternionOrbitData> od1(
      new AircraftOrbitData(Time::time_pgs(100.0), Geodetic(30, 40, 100),
                            vel_fixed, hpr[2], hpr[1], hpr[0]));
  AircraftOrbitData od2(*od1);
  BOOST_CHECK(distance(Geodetic(30, 40, 100), od2.position_geodetic()) < 0.1);
  BOOST_CHECK_CLOSE(od2.roll(), hpr[2], 1e-8);
  BOOST_CHECK_CLOSE(od2.pitch(), hpr[1], 1e-8);
  BOOST_CHECK_CLOSE(od2.heading(), hpr[0], 1e-8);
}

BOOST_AUTO_TEST_CASE(vertical_definition)
{
  // Body z is down. With no roll, pitch or heading it is opposite to the
  // vertical direction, which is the geodetic normal or the geocentric
  // radial direction depending on VerticalDefinition. At 45 degrees
  // latitude these differ by about 0.19 degrees.
  std::array<double, 3> vel_fixed = {{0.0, 0.0, 0.0}};
  Geodetic pos(45, 20, 100);
  AircraftOrbitData geodetic(Time::time_pgs(100.0), pos, vel_fixed, 0.0, 0.0,
                             0.0, AircraftOrbitData::GEODETIC_VERTICAL);
  AircraftOrbitData geocentric(Time::time_pgs(100.0), pos, vel_fixed, 0.0, 0.0,
                               0.0, AircraftOrbitData::GEOCENTRIC_VERTICAL);
  BOOST_CHECK_EQUAL(geodetic.vertical_definition(),
                    AircraftOrbitData::GEODETIC_VERTICAL);
  BOOST_CHECK_EQUAL(geocentric.vertical_definition(),
                    AircraftOrbitData::GEOCENTRIC_VERTICAL);
  ScLookVector body_z(0, 0, 1);
  CartesianFixedLookVector bz_geod = geodetic.cf_look_vector(body_z);
  CartesianFixedLookVector bz_geoc = geocentric.cf_look_vector(body_z);
  // Expected geodetic down direction from geodetic lat, lon
  double lat = 45 * Constant::deg_to_rad;
  double lon = 20 * Constant::deg_to_rad;
  BOOST_CHECK_SMALL(bz_geod.look_vector[0] + cos(lat) * cos(lon), 1e-8);
  BOOST_CHECK_SMALL(bz_geod.look_vector[1] + cos(lat) * sin(lon), 1e-8);
  BOOST_CHECK_SMALL(bz_geod.look_vector[2] + sin(lat), 1e-8);
  // Geocentric down is minus the position vector direction
  Ecr e(pos);
  double r =
      sqrt(e.position[0] * e.position[0] + e.position[1] * e.position[1] +
           e.position[2] * e.position[2]);
  BOOST_CHECK_SMALL(bz_geoc.look_vector[0] + e.position[0] / r, 1e-8);
  BOOST_CHECK_SMALL(bz_geoc.look_vector[1] + e.position[1] / r, 1e-8);
  BOOST_CHECK_SMALL(bz_geoc.look_vector[2] + e.position[2] / r, 1e-8);
  double dot = bz_geod.look_vector[0] * bz_geoc.look_vector[0] +
               bz_geod.look_vector[1] * bz_geoc.look_vector[1] +
               bz_geod.look_vector[2] * bz_geoc.look_vector[2];
  double ang = acos(dot) * Constant::rad_to_deg;
  BOOST_CHECK(ang > 0.1 && ang < 0.3);
  // Round trip through QuaternionOrbitData with the matching definition
  AircraftOrbitData back(geocentric, AircraftOrbitData::GEOCENTRIC_VERTICAL);
  BOOST_CHECK_SMALL(back.roll(), 1e-6);
  BOOST_CHECK_SMALL(back.pitch(), 1e-6);
  BOOST_CHECK_SMALL(back.heading(), 1e-6);
  // And a mismatched definition shows up as a pitch difference of the
  // geodetic/geocentric latitude difference
  AircraftOrbitData mism(geocentric, AircraftOrbitData::GEODETIC_VERTICAL);
  BOOST_CHECK(fabs(mism.pitch()) > 0.1 && fabs(mism.pitch()) < 0.3);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;

  std::array<double, 3> vel_fixed = {{0.0, 0.0, 0.0}};
  std::shared_ptr<AircraftOrbitData> od(new AircraftOrbitData(
      Time::time_pgs(100.0), Geodetic(0, 0, 100), vel_fixed, 0.0, 0.0, 0.0));
  std::string d = serialize_write_string(od);
  if(false)
    std::cerr << d;
  std::shared_ptr<AircraftOrbitData> odr =
      serialize_read_string<AircraftOrbitData>(d);
}

BOOST_AUTO_TEST_SUITE_END()
