#include <memory>
#include "unit_test_support.h"
#include "combine_orbit.h"
#include "orbit.h"

using namespace GeoCal;
using namespace blitz;

class CombineOrbitFixture : public GlobalFixture {
public:
  CombineOrbitFixture()
  {
    // Create simple KeplerOrbit instances with different time ranges
    t0 = Time::time_pgs(100.0);
    t1 = Time::time_pgs(200.0);
    t2 = Time::time_pgs(300.0);
    t3 = Time::time_pgs(400.0);
    t4 = Time::time_pgs(500.0);
    t5 = Time::time_pgs(600.0);

    // Non-overlapping orbits
    orb1 = std::make_shared<KeplerOrbit>(t0, t1); // [100, 200)
    orb2 = std::make_shared<KeplerOrbit>(t2, t3); // [300, 400)
    orb3 = std::make_shared<KeplerOrbit>(t4, t5); // [500, 600)

    // Overlapping orbits
    orb_overlap1 = std::make_shared<KeplerOrbit>(t0, t1); // [100, 200)
    orb_overlap2 =
        std::make_shared<KeplerOrbit>(Time::time_pgs(150.0),
                                      Time::time_pgs(250.0)); // [150, 250)
    orb_overlap3 = std::make_shared<KeplerOrbit>(t1, t2);     // [200, 300)

    // For constraint violation tests
    orb_bad1 = std::make_shared<KeplerOrbit>(
        Time::time_pgs(160.0),
        Time::time_pgs(280.0)); // Would cause 2 overlaps
  }

  Time t0, t1, t2, t3, t4, t5;
  std::shared_ptr<KeplerOrbit> orb1, orb2, orb3;
  std::shared_ptr<KeplerOrbit> orb_overlap1, orb_overlap2, orb_overlap3;
  std::shared_ptr<KeplerOrbit> orb_bad1;
};

BOOST_FIXTURE_TEST_SUITE(combine_orbit, CombineOrbitFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  std::shared_ptr<CombineOrbit> corb = std::make_shared<CombineOrbit>();
  corb->add_orbit(orb1);

  BOOST_CHECK_CLOSE(corb->min_time().pgs(), 100.0, 1e-6);
  BOOST_CHECK_CLOSE(corb->max_time().pgs(), 200.0, 1e-6);

  // Query orbit data in range
  Time t_query = Time::time_pgs(150.0);
  std::shared_ptr<OrbitData> od = corb->orbit_data(t_query);
  BOOST_CHECK(od);

  // Verify position matches underlying orbit
  std::shared_ptr<CartesianInertial> pos_combined = od->position_ci();
  std::shared_ptr<CartesianInertial> pos_original = orb1->position_ci(t_query);
  BOOST_CHECK_CLOSE(pos_combined->position[0], pos_original->position[0], 1e-6);
  BOOST_CHECK_CLOSE(pos_combined->position[1], pos_original->position[1], 1e-6);
  BOOST_CHECK_CLOSE(pos_combined->position[2], pos_original->position[2], 1e-6);
}

BOOST_AUTO_TEST_CASE(disjoint_orbits)
{
  std::shared_ptr<CombineOrbit> corb = std::make_shared<CombineOrbit>();
  corb->add_orbit(orb1); // [100, 200)
  corb->add_orbit(orb2); // [300, 400)
  corb->add_orbit(orb3); // [500, 600)

  BOOST_CHECK_CLOSE(corb->min_time().pgs(), 100.0, 1e-6);
  BOOST_CHECK_CLOSE(corb->max_time().pgs(), 600.0, 1e-6);

  // Query in first orbit
  std::shared_ptr<OrbitData> od1 = corb->orbit_data(Time::time_pgs(150.0));
  BOOST_CHECK(od1);

  // Query in second orbit
  std::shared_ptr<OrbitData> od2 = corb->orbit_data(Time::time_pgs(350.0));
  BOOST_CHECK(od2);

  // Query in third orbit
  std::shared_ptr<OrbitData> od3 = corb->orbit_data(Time::time_pgs(550.0));
  BOOST_CHECK(od3);

  // Query in gap - should throw exception
  try {
    corb->orbit_data(Time::time_pgs(250.0));
    BOOST_FAIL("Should have thrown exception for time in gap");
  } catch(const Exception& e) {
    BOOST_CHECK(true);
  }

  // Query before min_time - should throw exception
  try {
    corb->orbit_data(Time::time_pgs(50.0));
    BOOST_FAIL("Should have thrown exception for time before min");
  } catch(const Exception& e) {
    BOOST_CHECK(true);
  }

  // Query after max_time - should throw exception
  try {
    corb->orbit_data(Time::time_pgs(650.0));
    BOOST_FAIL("Should have thrown exception for time after max");
  } catch(const Exception& e) {
    BOOST_CHECK(true);
  }
}

BOOST_AUTO_TEST_CASE(overlapping_orbits)
{
  std::shared_ptr<CombineOrbit> corb = std::make_shared<CombineOrbit>();
  corb->add_orbit(orb_overlap1); // [100, 200)
  corb->add_orbit(orb_overlap2); // [150, 250)
  corb->add_orbit(orb_overlap3); // [200, 300)

  BOOST_CHECK_CLOSE(corb->min_time().pgs(), 100.0, 1e-6);
  BOOST_CHECK_CLOSE(corb->max_time().pgs(), 300.0, 1e-6);

  // Query in overlap region [150, 200) - should prefer orbit with earliest min_time (orb_overlap1)
  Time t_overlap = Time::time_pgs(175.0);
  std::shared_ptr<OrbitData> od_overlap = corb->orbit_data(t_overlap);
  std::shared_ptr<CartesianInertial> pos_overlap = od_overlap->position_ci();
  std::shared_ptr<CartesianInertial> pos_orb1 =
      orb_overlap1->position_ci(t_overlap);
  BOOST_CHECK_CLOSE(pos_overlap->position[0], pos_orb1->position[0], 1e-6);
  BOOST_CHECK_CLOSE(pos_overlap->position[1], pos_orb1->position[1], 1e-6);
  BOOST_CHECK_CLOSE(pos_overlap->position[2], pos_orb1->position[2], 1e-6);

  // Query at exact boundary (200) - should use orb_overlap3
  Time t_boundary = Time::time_pgs(200.0);
  std::shared_ptr<OrbitData> od_boundary = corb->orbit_data(t_boundary);
  std::shared_ptr<CartesianInertial> pos_boundary = od_boundary->position_ci();
  std::shared_ptr<CartesianInertial> pos_orb3 =
      orb_overlap3->position_ci(t_boundary);
  BOOST_CHECK_CLOSE(pos_boundary->position[0], pos_orb3->position[0], 1e-6);
  BOOST_CHECK_CLOSE(pos_boundary->position[1], pos_orb3->position[1], 1e-6);
  BOOST_CHECK_CLOSE(pos_boundary->position[2], pos_orb3->position[2], 1e-6);

  // Query in non-overlapping region of orb_overlap2 [200, 250)
  Time t_middle = Time::time_pgs(225.0);
  std::shared_ptr<OrbitData> od_middle = corb->orbit_data(t_middle);
  std::shared_ptr<CartesianInertial> pos_middle = od_middle->position_ci();
  std::shared_ptr<CartesianInertial> pos_orb2 =
      orb_overlap2->position_ci(t_middle);
  BOOST_CHECK_CLOSE(pos_middle->position[0], pos_orb2->position[0], 1e-6);
  BOOST_CHECK_CLOSE(pos_middle->position[1], pos_orb2->position[1], 1e-6);
  BOOST_CHECK_CLOSE(pos_middle->position[2], pos_orb2->position[2], 1e-6);
}

BOOST_AUTO_TEST_CASE(add_order_independence)
{
  // Add orbits in non-sorted order
  std::shared_ptr<CombineOrbit> corb = std::make_shared<CombineOrbit>();
  corb->add_orbit(orb2); // [300, 400) - added first
  corb->add_orbit(orb1); // [100, 200) - added second (earlier)
  corb->add_orbit(orb3); // [500, 600) - added third

  // The list is kept sorted by min_time
  BOOST_CHECK_CLOSE(corb->min_time().pgs(), 100.0, 1e-6);
  BOOST_CHECK_CLOSE(corb->max_time().pgs(), 600.0, 1e-6);
  BOOST_REQUIRE_EQUAL(corb->orbit_list().size(), 3U);
  BOOST_CHECK(corb->orbit_list()[0] == orb1);
  BOOST_CHECK(corb->orbit_list()[1] == orb2);
  BOOST_CHECK(corb->orbit_list()[2] == orb3);

  // Query each orbit
  std::shared_ptr<OrbitData> od1 = corb->orbit_data(Time::time_pgs(150.0));
  std::shared_ptr<OrbitData> od2 = corb->orbit_data(Time::time_pgs(350.0));
  std::shared_ptr<OrbitData> od3 = corb->orbit_data(Time::time_pgs(550.0));
  BOOST_CHECK(od1);
  BOOST_CHECK(od2);
  BOOST_CHECK(od3);
}

BOOST_AUTO_TEST_CASE(cache_effectiveness)
{
  std::shared_ptr<CombineOrbit> corb = std::make_shared<CombineOrbit>();
  corb->add_orbit(orb1);
  corb->add_orbit(orb2);

  // Query same orbit multiple times
  Time t = Time::time_pgs(150.0);
  for(int i = 0; i < 10; ++i) {
    std::shared_ptr<OrbitData> od = corb->orbit_data(t);
    BOOST_CHECK(od);
  }

  // Query consecutive times in same orbit
  for(int t_pgs = 110; t_pgs < 190; t_pgs += 10) {
    std::shared_ptr<OrbitData> od = corb->orbit_data(Time::time_pgs(t_pgs));
    BOOST_CHECK(od);
  }
}

BOOST_AUTO_TEST_CASE(overlap_constraints)
{
  // Test case: Create a situation where an orbit already has 1 overlap at its max_time,
  // then try to add another that also overlaps at that same end (should fail)

  // Setup:
  // 1. Add orb1 [100, 200)
  // 2. Add orb2 [180, 280) - overlaps orb1 at [180, 200), which is at orb1's max_time
  // 3. Try to add orb3 [150, 250) - would also overlap orb1 at [150, 200), at orb1's max_time
  //    This should fail because orb1 already has 1 max_time overlap (with orb2)

  std::shared_ptr<CombineOrbit> corb = std::make_shared<CombineOrbit>();
  corb->add_orbit(orb_overlap1); // [100, 200)

  std::shared_ptr<KeplerOrbit> orb_first_overlap(
      new KeplerOrbit(Time::time_pgs(180.0), Time::time_pgs(280.0)));
  corb->add_orbit(
      orb_first_overlap); // [180, 280) - overlaps orb_overlap1 at max_time

  // Now try to add another orbit that would create a second overlap at orb_overlap1's max_time
  std::shared_ptr<KeplerOrbit> orb_bad(
      new KeplerOrbit(Time::time_pgs(150.0), Time::time_pgs(250.0)));

  try {
    corb->add_orbit(
        orb_bad); // [150, 250) - would be second max_time overlap for orb_overlap1
    BOOST_FAIL("Should have thrown exception for constraint violation");
  } catch(const Exception& e) {
    BOOST_CHECK(true);
  }
}

BOOST_AUTO_TEST_CASE(time_with_derivative)
{
  std::shared_ptr<CombineOrbit> corb = std::make_shared<CombineOrbit>();
  corb->add_orbit(orb1);

  Time t = Time::time_pgs(150.0);
  TimeWithDerivative td =
      TimeWithDerivative::time_pgs(AutoDerivative<double>(t.pgs(), 0, 1));

  std::shared_ptr<OrbitData> od = corb->orbit_data(td);
  BOOST_CHECK(od);

  // Verify position matches
  std::shared_ptr<CartesianInertial> pos_td = od->position_ci();
  std::shared_ptr<CartesianInertial> pos_t = orb1->position_ci(t);
  BOOST_CHECK_CLOSE(pos_td->position[0], pos_t->position[0], 1e-6);
  BOOST_CHECK_CLOSE(pos_td->position[1], pos_t->position[1], 1e-6);
  BOOST_CHECK_CLOSE(pos_td->position[2], pos_t->position[2], 1e-6);

  // Test derivative calculation (similar to other orbit tests)
  double eps = 1e-3;
  std::shared_ptr<CartesianInertial> p0 = corb->position_ci(td.value());
  std::shared_ptr<CartesianInertial> p1 = corb->position_ci(td.value() + eps);
  Array<double, 2> jac_fd(3, 1);
  jac_fd(0, 0) = (p1->position[0] - p0->position[0]) / eps;
  jac_fd(1, 0) = (p1->position[1] - p0->position[1]) / eps;
  jac_fd(2, 0) = (p1->position[2] - p0->position[2]) / eps;
  Array<double, 2> jac_calc(3, 1);
  std::array<AutoDerivative<double>, 3> p2 =
      corb->position_ci_with_derivative(td);
  jac_calc(0, Range::all()) = p2[0].gradient();
  jac_calc(1, Range::all()) = p2[1].gradient();
  jac_calc(2, Range::all()) = p2[2].gradient();
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_fd, jac_calc, 0.1);
}

BOOST_AUTO_TEST_CASE(empty_orbit_list)
{
  std::shared_ptr<CombineOrbit> corb = std::make_shared<CombineOrbit>();

  // Query on empty list should throw exception
  try {
    corb->orbit_data(Time::time_pgs(150.0));
    BOOST_FAIL("Should have thrown exception for empty orbit list");
  } catch(const Exception& e) {
    BOOST_CHECK(true);
  }
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;

  std::shared_ptr<CombineOrbit> corb = std::make_shared<CombineOrbit>();
  corb->add_orbit(orb1);
  corb->add_orbit(orb2);
  corb->add_orbit(orb3);

  std::string d = serialize_write_string(corb);
  if(false)
    std::cerr << d;
  std::shared_ptr<CombineOrbit> corb_restored =
      serialize_read_string<CombineOrbit>(d);

  // Check min/max time
  BOOST_CHECK_CLOSE(corb_restored->min_time().pgs(), 100.0, 1e-6);
  BOOST_CHECK_CLOSE(corb_restored->max_time().pgs(), 600.0, 1e-6);

  // Check orbit_data queries work
  Time t1_query = Time::time_pgs(150.0);
  std::shared_ptr<OrbitData> od1 = corb_restored->orbit_data(t1_query);
  std::shared_ptr<CartesianInertial> pos1 = od1->position_ci();
  std::shared_ptr<CartesianInertial> pos1_expected =
      orb1->position_ci(t1_query);
  BOOST_CHECK_CLOSE(pos1->position[0], pos1_expected->position[0], 1e-6);
  BOOST_CHECK_CLOSE(pos1->position[1], pos1_expected->position[1], 1e-6);
  BOOST_CHECK_CLOSE(pos1->position[2], pos1_expected->position[2], 1e-6);

  Time t2_query = Time::time_pgs(350.0);
  std::shared_ptr<OrbitData> od2 = corb_restored->orbit_data(t2_query);
  std::shared_ptr<CartesianInertial> pos2 = od2->position_ci();
  std::shared_ptr<CartesianInertial> pos2_expected =
      orb2->position_ci(t2_query);
  BOOST_CHECK_CLOSE(pos2->position[0], pos2_expected->position[0], 1e-6);
  BOOST_CHECK_CLOSE(pos2->position[1], pos2_expected->position[1], 1e-6);
  BOOST_CHECK_CLOSE(pos2->position[2], pos2_expected->position[2], 1e-6);
}

BOOST_AUTO_TEST_SUITE_END()
