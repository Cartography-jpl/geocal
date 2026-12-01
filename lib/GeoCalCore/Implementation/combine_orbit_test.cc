#include <memory>
#include "unit_test_support.h"
#include "combine_orbit.h"
#include "orbit.h"
#include <atomic>
#include <thread>
#include <vector>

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
    // A different orbit, so the tests can tell which one is used.
    orb_overlap2 = std::make_shared<KeplerOrbit>(
        Time::time_pgs(150.0), Time::time_pgs(250.0),
        Time::time_pgs(173357492.32), 7100000);           // [150, 250)
    orb_overlap3 = std::make_shared<KeplerOrbit>(t1, t2); // [200, 300)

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

// add_orbit notifies the observers (finding 65)
BOOST_AUTO_TEST_CASE(add_orbit_notifies)
{
  CombineOrbit co;
  CountObserver<Orbit> obs;
  co.add_observer(obs);
  co.add_orbit(orb1);
  BOOST_CHECK_EQUAL(obs.count, 1);
  co.add_orbit(orb2);
  BOOST_CHECK_EQUAL(obs.count, 2);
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

  // At 200 orb_overlap1 has ended; orb_overlap2 and orb_overlap3 both
  // contain it, so orb_overlap2 (the earlier min_time) is used. At 250
  // orb_overlap2 has ended, so orb_overlap3 is used.
  Time t_boundary = Time::time_pgs(200.0);
  std::shared_ptr<CartesianInertial> pos_boundary =
      corb->orbit_data(t_boundary)->position_ci();
  std::shared_ptr<CartesianInertial> pos_orb2_boundary =
      orb_overlap2->position_ci(t_boundary);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(pos_boundary->position[i], pos_orb2_boundary->position[i],
                      1e-6);
  Time t_boundary2 = Time::time_pgs(250.0);
  pos_boundary = corb->orbit_data(t_boundary2)->position_ci();
  std::shared_ptr<CartesianInertial> pos_orb3 =
      orb_overlap3->position_ci(t_boundary2);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(pos_boundary->position[i], pos_orb3->position[i], 1e-6);

  // Query in the overlap of orb_overlap2 and orb_overlap3 [200, 250)
  Time t_middle = Time::time_pgs(225.0);
  std::shared_ptr<OrbitData> od_middle = corb->orbit_data(t_middle);
  std::shared_ptr<CartesianInertial> pos_middle = od_middle->position_ci();
  std::shared_ptr<CartesianInertial> pos_orb2 =
      orb_overlap2->position_ci(t_middle);
  BOOST_CHECK_CLOSE(pos_middle->position[0], pos_orb2->position[0], 1e-6);
  BOOST_CHECK_CLOSE(pos_middle->position[1], pos_orb2->position[1], 1e-6);
  BOOST_CHECK_CLOSE(pos_middle->position[2], pos_orb2->position[2], 1e-6);

  // The answer doesn't depend on the earlier queries: after a query
  // that used orb_overlap2, the overlap region still uses orb_overlap1,
  // for both Time and TimeWithDerivative.
  BOOST_CHECK(std::abs(orb_overlap2->position_ci(t_overlap)->position[0] -
                       pos_orb1->position[0]) > 1000);
  pos_overlap = corb->orbit_data(t_overlap)->position_ci();
  BOOST_CHECK_CLOSE(pos_overlap->position[0], pos_orb1->position[0], 1e-6);
  corb->orbit_data(t_middle);
  TimeWithDerivative td = TimeWithDerivative::time_pgs(t_overlap.pgs());
  BOOST_CHECK_CLOSE(corb->orbit_data(td)->position_ci()->position[0],
                    pos_orb1->position[0], 1e-6);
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

BOOST_AUTO_TEST_CASE(threads)
{
  // Several threads sharing one CombineOrbit, each going between the
  // orbits. The threads count what is wrong and we check here
  // (Boost.Test isn't thread safe).
  auto corb = std::make_shared<CombineOrbit>();
  corb->add_orbit(orb_overlap1); // [100, 200)
  corb->add_orbit(orb_overlap2); // [150, 250)
  corb->add_orbit(orb_overlap3); // [200, 300)
  const std::vector<double> tlist = {110, 175, 225, 260, 199};
  const std::vector<std::shared_ptr<KeplerOrbit>> expect = {
      orb_overlap1, orb_overlap1, orb_overlap2, orb_overlap3, orb_overlap1};
  const std::size_t nthread = 4;
  std::atomic<int> nbad{0};
  ThreadErrors errs;
  std::vector<std::thread> workers;
  workers.reserve(nthread);
  for(std::size_t t = 0; t < nthread; ++t)
    workers.emplace_back(errs.wrap([&, t] {
      for(int rep = 0; rep < 200; ++rep)
        for(std::size_t i = 0; i < tlist.size(); ++i) {
          std::size_t j = (i + t) % tlist.size();
          Time tm = Time::time_pgs(tlist[j]);
          if(std::abs(corb->position_ci(tm)->position[0] -
                      expect[j]->position_ci(tm)->position[0]) > 1e-3)
            ++nbad;
        }
    }));
  for(auto& w : workers)
    w.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(nbad.load(), 0);
}

BOOST_AUTO_TEST_CASE(nested_orbits)
{
  // An orbit inside another is allowed. A time in the outer orbit after
  // the inner one ends was "not found". Both add orders.
  auto outer = std::make_shared<KeplerOrbit>(Time::time_pgs(0.0),
                                             Time::time_pgs(1000.0));
  auto inner = std::make_shared<KeplerOrbit>(
      Time::time_pgs(100.0), Time::time_pgs(150.0),
      Time::time_pgs(173357492.32), 7100000);
  for(int order = 0; order < 2; ++order) {
    auto corb = std::make_shared<CombineOrbit>();
    if(order == 0) {
      corb->add_orbit(outer);
      corb->add_orbit(inner);
    } else {
      corb->add_orbit(inner);
      corb->add_orbit(outer);
    }
    for(double t : {50.0, 125.0, 200.0, 999.0}) {
      Time tm = Time::time_pgs(t);
      BOOST_CHECK_CLOSE(corb->position_ci(tm)->position[0],
                        outer->position_ci(tm)->position[0], 1e-6);
    }
    BOOST_CHECK(
        std::abs(inner->position_ci(Time::time_pgs(125.0))->position[0] -
                 outer->position_ci(Time::time_pgs(125.0))->position[0]) >
        1000);
  }
}

BOOST_AUTO_TEST_CASE(same_min_time)
{
  // Two orbits starting at the same time: the one that ends first is
  // used where both apply, whatever the add order, and after a
  // serialization round trip.
  auto shorter = std::make_shared<KeplerOrbit>(Time::time_pgs(100.0),
                                               Time::time_pgs(200.0));
  auto longer = std::make_shared<KeplerOrbit>(
      Time::time_pgs(100.0), Time::time_pgs(300.0),
      Time::time_pgs(173357492.32), 7100000);
  for(int order = 0; order < 2; ++order) {
    auto corb = std::make_shared<CombineOrbit>();
    if(order == 0) {
      corb->add_orbit(shorter);
      corb->add_orbit(longer);
    } else {
      corb->add_orbit(longer);
      corb->add_orbit(shorter);
    }
    std::vector<std::shared_ptr<CombineOrbit>> clist;
    clist.reserve(2);
    clist.push_back(corb);
    if(have_serialize_supported())
      clist.push_back(
          serialize_read_string<CombineOrbit>(serialize_write_string(corb)));
    for(const auto& c : clist) {
      Time tm = Time::time_pgs(150.0);
      BOOST_CHECK_CLOSE(c->position_ci(tm)->position[0],
                        shorter->position_ci(tm)->position[0], 1e-6);
      tm = Time::time_pgs(250.0);
      BOOST_CHECK_CLOSE(c->position_ci(tm)->position[0],
                        longer->position_ci(tm)->position[0], 1e-6);
    }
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
