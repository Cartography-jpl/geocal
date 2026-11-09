#include "unit_test_support.h"
#include "spice_orbit.h"
#include "spice_helper.h"
#include "geodetic.h"
#include "camera.h"
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(spice_orbit, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  SpiceOrbit orb(SpiceOrbit::ISS_ID, test_data_dir() + "iss_kernel/iss.ker");
  Time t = Time::parse_time("2015-10-27T00:05:09Z");
  Geodetic pexpect(-51.7997916717, 19.9585630358, 425544.77021);
  BOOST_CHECK(distance(*orb.position_cf(t), pexpect) < 1.0);
  SimpleCamera ncam(0, 0, 0);
  FrameCoordinate fc(0.5, 1504.0 / 2);
  Geodetic pexpect2(-51.8115033708, 19.9584118416);
  BOOST_CHECK(
      distance(*orb.reference_surface_intersect_approximate(t, ncam, fc),
               pexpect2) < 1.0);
}

BOOST_AUTO_TEST_CASE(orbit_properties)
{
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  SpiceOrbit orb(SpiceOrbit::ISS_ID, test_data_dir() + "iss_kernel/iss.ker");
  BOOST_CHECK_EQUAL(orb.satellite_id(), (int)SpiceOrbit::ISS_ID);
  Time t = Time::parse_time("2015-10-27T00:05:09Z");
  boost::shared_ptr<OrbitData> od = orb.orbit_data(t);
  // (Tolerance: the look vector goes via the inertial frame.)
  // The attitude is built so spacecraft z points at the center of the
  // earth and x is along the velocity (to the extent perpendicular to z).
  ScLookVector z(0, 0, 1);
  CartesianFixedLookVector zcf = od->cf_look_vector(z);
  boost::shared_ptr<CartesianFixed> p = od->position_cf();
  double r =
      sqrt(p->position[0] * p->position[0] + p->position[1] * p->position[1] +
           p->position[2] * p->position[2]);
  for(int i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(zcf.look_vector[i] + p->position[i] / r, 1e-4);
  // Print contains the satellite id and the kernel
  std::string s = orb.print_to_string();
  BOOST_CHECK(s.find("SpiceOrbit") != std::string::npos);
  BOOST_CHECK(s.find("iss.ker") != std::string::npos);
  // Orbit for something other than earth isn't supported
  SpiceOrbit orb_mars(SpiceOrbit::ISS_ID, "", 499);
  BOOST_CHECK_THROW(orb_mars.orbit_data(t), Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<Orbit> orb(new SpiceOrbit(
      SpiceOrbit::ISS_ID, test_data_dir() + "iss_kernel/iss.ker"));
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  boost::shared_ptr<SpiceOrbit> orbr = serialize_read_string<SpiceOrbit>(d);
}

BOOST_AUTO_TEST_SUITE_END()
