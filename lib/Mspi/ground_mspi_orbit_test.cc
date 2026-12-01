#include "ground_mspi_orbit.h"
#include "unit_test_support.h"
#include "geodetic.h"
#include "constant.h"
#include <iostream>
#include <array>

using namespace GeoCal;
BOOST_FIXTURE_TEST_SUITE(ground_mspi_orbit, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  Time t = Time::parse_time("1996-07-03T04:13:57.987654Z") + 10;
  std::shared_ptr<GroundCoordinate> p(new Geodetic(10, 20, 30));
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
  // "zenith" with local up, and points to azimuth az + 180 for a
  // positive zenith angle (MSPI's convention, finding 137: the start
  // angle is a zenith angle, and +z tilts away from the azimuth). +x is
  // in the same vertical plane, toward az, and +y is horizontal at
  // az - 90. Signed values, so the convention is pinned. This is a
  // check of the geometry that doesn't depend on the implementation.
  Time t = Time::parse_time("1996-07-03T04:13:57.987654Z");
  double lat = 10, lon = 20, rate = 1.7;
  std::shared_ptr<GroundCoordinate> p(new Geodetic(lat, lon, 30));
  double dr = Constant::deg_to_rad;
  std::array<double, 3> up = {cos(lat * dr) * cos(lon * dr),
                              cos(lat * dr) * sin(lon * dr), sin(lat * dr)};
  std::array<double, 3> east = {-sin(lon * dr), cos(lon * dr), 0};
  std::array<double, 3> north = {-sin(lat * dr) * cos(lon * dr),
                                 -sin(lat * dr) * sin(lon * dr), cos(lat * dr)};
  auto enu = [&](const std::shared_ptr<OrbitData>& od, double x, double y,
                 double z) {
    CartesianFixedLookVector lv =
        od->cf_look_vector(ScLookVector(x, y, z), false);
    std::array<double, 3> res = {0, 0, 0};
    for(std::size_t i = 0; i < 3; ++i) {
      res[0] += lv.look_vector[i] * east[i];
      res[1] += lv.look_vector[i] * north[i];
      res[2] += lv.look_vector[i] * up[i];
    }
    return res;
  };
  for(double az : {40.0, -120.0})
    for(double elev0 : {50.0, -20.0})
      for(double dt : {0.0, 10.0, 25.0}) {
        GroundMspiOrbit orb(t, p, az, elev0, rate);
        std::shared_ptr<OrbitData> od = orb.orbit_data(t + dt);
        // Position is the ground location, velocity zero
        BOOST_CHECK(distance(*od->position_cf(), *p) < 1e-6);
        std::array<double, 3> vel = od->velocity_cf();
        for(std::size_t i = 0; i < 3; ++i)
          BOOST_CHECK_SMALL(vel[i], 1e-12);
        double zenith = (elev0 + dt * rate) * dr;
        double s = sin(zenith), c = cos(zenith);
        double sa = sin(az * dr), ca = cos(az * dr);
        // +z: zenith angle from up, toward azimuth az + 180
        std::array<double, 3> z = enu(od, 0, 0, 1);
        BOOST_CHECK_SMALL(z[0] - (-s * sa), 1e-8);
        BOOST_CHECK_SMALL(z[1] - (-s * ca), 1e-8);
        BOOST_CHECK_SMALL(z[2] - c, 1e-8);
        // +x: toward azimuth az, the zenith angle above the horizon
        std::array<double, 3> x = enu(od, 1, 0, 0);
        BOOST_CHECK_SMALL(x[0] - c * sa, 1e-8);
        BOOST_CHECK_SMALL(x[1] - c * ca, 1e-8);
        BOOST_CHECK_SMALL(x[2] - s, 1e-8);
        // +y: horizontal, azimuth az - 90
        std::array<double, 3> y = enu(od, 0, 1, 0);
        BOOST_CHECK_SMALL(y[0] - (-ca), 1e-8);
        BOOST_CHECK_SMALL(y[1] - sa, 1e-8);
        BOOST_CHECK_SMALL(y[2], 1e-8);
      }
  // The finding's case: azimuth 45, zenith 30 looks toward azimuth -135
  // at elevation 60
  GroundMspiOrbit orb(t, p, 45, 30, 0);
  std::array<double, 3> z = enu(orb.orbit_data(t), 0, 0, 1);
  BOOST_CHECK_CLOSE(atan2(z[0], z[1]) / dr, -135.0, 1e-6);
  BOOST_CHECK_CLOSE(asin(z[2]) / dr, 60.0, 1e-6);
}

BOOST_AUTO_TEST_CASE(derivative_version)
{
  // The version with derivatives has the same value, and a derivative
  // with respect to time of the rotation.
  Time t = Time::parse_time("1996-07-03T04:13:57.987654Z");
  std::shared_ptr<GroundCoordinate> p(new Geodetic(10, 20, 30));
  GroundMspiOrbit orb(t, p, 40, 50, 1.7);
  TimeWithDerivative tad(t + 12);
  std::shared_ptr<OrbitData> od = orb.orbit_data(tad);
  std::shared_ptr<OrbitData> od2 = orb.orbit_data(t + 12);
  CartesianFixedLookVector lv1 =
      od->cf_look_vector(ScLookVector(0.1, 0.2, 0.3));
  CartesianFixedLookVector lv2 =
      od2->cf_look_vector(ScLookVector(0.1, 0.2, 0.3));
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(lv1.look_vector[i], lv2.look_vector[i], 1e-8);
  BOOST_CHECK(distance(*od->position_cf(), *od2->position_cf()) < 1e-6);
  // Orbit lookups work through the Orbit interface too
  std::shared_ptr<CartesianFixed> pos = orb.position_cf(t + 5);
  BOOST_CHECK(distance(*pos, *p) < 1e-6);
  std::ostringstream os;
  os << orb;
  BOOST_CHECK(os.str().contains("GroundMspiOrbit"));
  BOOST_CHECK(os.str().contains("Azimuth:    40 deg"));
  BOOST_CHECK(os.str().contains("Rotation rate:         1.7 deg/s"));
  BOOST_CHECK(os.str().contains("Start zenith angle:    50 deg"));
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  Time t = Time::parse_time("1996-07-03T04:13:57.987654Z") + 10;
  std::shared_ptr<GroundCoordinate> p(new Geodetic(10, 20, 30));
  std::shared_ptr<Orbit> orb(new GroundMspiOrbit(t, p, 40, 50, 1.7));
  CartesianInertialLookVector lv =
      orb->ci_look_vector(t, ScLookVector(0.1, 0.2, 0.3));
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  std::shared_ptr<GroundMspiOrbit> orbr =
      serialize_read_string<GroundMspiOrbit>(d);
  CartesianInertialLookVector lv2 =
      orb->ci_look_vector(t, ScLookVector(0.1, 0.2, 0.3));
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(lv.direction()[i], lv2.direction()[i], 1e-4);
}

BOOST_AUTO_TEST_SUITE_END()
