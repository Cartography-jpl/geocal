#include "unit_test_support.h"
#include "orbit.h"
#include "velocity_aberration_exact.h"
#include "orbit_data_image_ground_connection.h"
#include "simple_dem.h"
#include "constant.h"
#include "ecr.h"
#include "geodetic.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(velocity_aberration_exact, GlobalFixture)

BOOST_AUTO_TEST_CASE(velocity_aberration_exact)
{
  if(!have_serialize_supported())
    return;
  // Test data we generated in python. We could duplicate the
  // generation in C++, but no real reason to. This comes from
  // test_create_steep_igc in glas_gfm_test.py
  auto igc = serialize_read<OrbitDataImageGroundConnection>(
      test_data_dir() + "steep_igc_gfm.xml");

  // A sample point that we got the MSP calculation for
  ImageCoordinate ic(100, 50); // Not 100% sure about 1/2 pixel
  // differences between GeoCal and MSP
  // image coordinate definition
  Ecr pt_msp(-6157942.08181512, 1596836.45707547, -457258.25167518);

  // Starting point, using our first order aberration correction.
  // This is pretty small, 0.434168 m. But at least as a reference we
  // want our calculation identical to MSP. And for WV-2 like data
  // this is about a pixel
  double initial_distance = distance(*igc->ground_coordinate(ic), pt_msp);
  if(false)
    std::cerr << "Initial distance: " << initial_distance << "\n";
  BOOST_CHECK(initial_distance > 0.43);

  igc->velocity_aberration(boost::make_shared<VelocityAberrationExact>());
  double corrected_distance = distance(*igc->ground_coordinate(ic), pt_msp);
  if(false)
    std::cerr << "corrected distance: " << corrected_distance << "\n";
  BOOST_CHECK(corrected_distance < 1e-3);
}

BOOST_AUTO_TEST_CASE(reverse_not_implemented)
{
  VelocityAberrationExact va;
  Geodetic sc(0, 0, 500e3);
  Geodetic gc(0, 1, 0);
  boost::array<double, 3> vel = {{0, 7000, 0}};
  BOOST_CHECK_THROW(va.velocity_aberration_reverse(sc, gc, vel), Exception);
  // Forward calc is fine, and with zero velocity it is just the straight
  // look vector from spacecraft to ground
  boost::array<double, 3> zero = {{0, 0, 0}};
  CartesianFixedLookVector lv = va.velocity_aberration_apply(sc, gc, zero);
  Ecr e_sc(sc), e_gc(gc);
  double d = distance(sc, gc);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(
        lv.look_vector[i] - (e_gc.position[i] - e_sc.position[i]) / d, 1e-6);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<VelocityAberrationExact> a =
      boost::make_shared<VelocityAberrationExact>();
  std::string d = serialize_write_string(a);
  if(false)
    std::cerr << d;
  boost::shared_ptr<VelocityAberrationExact> ar =
      serialize_read_string<VelocityAberrationExact>(d);
}

BOOST_AUTO_TEST_SUITE_END()
