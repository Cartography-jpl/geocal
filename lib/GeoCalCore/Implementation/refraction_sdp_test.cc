#include <memory>
#include "unit_test_support.h"
#include "orbit.h"
#include "refraction_sdp.h"
#include "simple_dem.h"
#include "constant.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(refraction_sdp, GlobalFixture)

BOOST_AUTO_TEST_CASE(displacement)
{
  RefractionSdp r(0, 0);
  // These expected results come from the original refraction
  // documentation.
  BOOST_CHECK_CLOSE(r.surface_zenith(10 * Constant::deg_to_rad) *
                        Constant::rad_to_deg,
                    9.997066, 1e-4);
  BOOST_CHECK_CLOSE(r.surface_zenith(80 * Constant::deg_to_rad) *
                        Constant::rad_to_deg,
                    79.906069, 1e-4);
  BOOST_CHECK_CLOSE(r.index_refraction_surface(), 1.0002905, 1e-5);
  BOOST_CHECK_CLOSE(r.displacement(10 * Constant::deg_to_rad) * 6371000,
                    0.5678776, 1e-4);
  BOOST_CHECK_CLOSE(r.displacement(80 * Constant::deg_to_rad) * 6371000,
                    448.95736, 1e-4);
}

BOOST_AUTO_TEST_CASE(refraction_sdp)
{
  // Nominal orbit, with a fairly steep angle (MISR DF camera)
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  KeplerOrbit orb;
  std::shared_ptr<OrbitData> od = orb.orbit_data(tmin);
  SimpleCamera cam;
  FrameCoordinate fc(0, 1504 / 2);
  SimpleDem dem;
  std::shared_ptr<GroundCoordinate> gc = od->surface_intersect(cam, fc, dem);
  RefractionSdp ref(0.0, gc->latitude());
  std::shared_ptr<GroundCoordinate> gc_corr = dem.intersect(
      *od->position_cf(), ref.refraction_apply(*od->position_cf(), *gc), 10);

  // Simple check that we have signs correct. Refraction should bring
  // the ground point closer to the satellite.
  BOOST_CHECK(distance(*gc_corr, *od->position_cf()) <
              distance(*gc, *od->position_cf()));
  // From table in 6-5 in "Theoretical Basis of the SDP
  // Toolkit Geolocation Package for the ECS" the distance of the
  // correction should be about 58 meters (for space zenith angle of
  // 70.000). This particular test has a space zenith of 70.7622. We
  // get a distance of 63.5987, which seems like a reasonable result.
  BOOST_CHECK_CLOSE(distance(*gc, *gc_corr), 63.65053687018144, 1e-2);

  std::shared_ptr<GroundCoordinate> gc_reverse =
      dem.intersect(*od->position_cf(),
                    ref.refraction_reverse(*od->position_cf(), *gc_corr), 10);
  BOOST_CHECK(distance(*gc_reverse, *gc) < 0.02);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<RefractionSdp> r = std::make_shared<RefractionSdp>(0, 0);
  std::string d = serialize_write_string(r);
  if(false)
    std::cerr << d;
  std::shared_ptr<RefractionSdp> rr = serialize_read_string<RefractionSdp>(d);
  BOOST_CHECK_CLOSE(rr->surface_zenith(10 * Constant::deg_to_rad) *
                        Constant::rad_to_deg,
                    9.997066, 1e-4);
  BOOST_CHECK_CLOSE(rr->surface_zenith(80 * Constant::deg_to_rad) *
                        Constant::rad_to_deg,
                    79.906069, 1e-4);
  BOOST_CHECK_CLOSE(rr->index_refraction_surface(), 1.0002905, 1e-5);
  BOOST_CHECK_CLOSE(rr->displacement(10 * Constant::deg_to_rad) * 6371000,
                    0.5678776, 1e-4);
  BOOST_CHECK_CLOSE(rr->displacement(80 * Constant::deg_to_rad) * 6371000,
                    448.95736, 1e-4);
}

BOOST_AUTO_TEST_SUITE_END()
