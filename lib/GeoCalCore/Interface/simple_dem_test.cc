#include "unit_test_support.h"
#include "simple_dem.h"
#include "geocal_datum.h"
#include "ecr.h"
#include "geodetic.h"
#include <memory>
#include <cmath>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(simple_dem, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  SimpleDem d;
  double height1 = 120;
  double height2 = -230;
  Geodetic g1(50, 40, height1);
  Geodetic g2(60, 30, height2);
  BOOST_CHECK_CLOSE(d.distance_to_surface(g1), height1, 1e-4);
  BOOST_CHECK_CLOSE(d.distance_to_surface(g2), height2, 1e-4);
  Geodetic g1expect(50, 40, 0);
  Geodetic g2expect(60, 30, 0);
  BOOST_CHECK(distance(*d.surface_point(g1), g1expect) < 1e-4);
  BOOST_CHECK(distance(*d.surface_point(g2), g2expect) < 1e-4);
  BOOST_CHECK(fabs(d.height_reference_surface(g1) - 0) < 1e-4);
  BOOST_CHECK(fabs(d.height_reference_surface(g2) - 0) < 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<Dem> dem(new SimpleDem());
  std::string d = serialize_write_string(dem);
  if(false)
    std::cerr << d;
  std::shared_ptr<Dem> demr = serialize_read_string<Dem>(d);
  double height1 = 120;
  double height2 = -230;
  Geodetic g1(50, 40, height1);
  Geodetic g2(60, 30, height2);
  BOOST_CHECK_CLOSE(demr->distance_to_surface(g1), height1, 1e-4);
  BOOST_CHECK_CLOSE(demr->distance_to_surface(g2), height2, 1e-4);
}

BOOST_AUTO_TEST_CASE(simple_datum)
{
  SimpleDatum datum;
  Geodetic g(60, 30, 100);
  BOOST_CHECK(fabs(datum.undulation(g) - 0) < 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization_datum)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<Datum> datum(new SimpleDatum());
  std::string d = serialize_write_string(datum);
  if(false)
    std::cerr << d;
  std::shared_ptr<Datum> datumr = serialize_read_string<Datum>(d);
  Geodetic g(60, 30, 100);
  BOOST_CHECK(fabs(datumr->undulation(g) - 0) < 1e-4);
}

BOOST_AUTO_TEST_CASE(failure_case)
{
  Ecr cf(-2476218.3081625318, -4239788.305709024, 4088301.3991399906);
  CartesianFixedLookVector lv(-16.508420817465716, 21.316931438730403,
                              12.989757605481763);
  SimpleDem dem;
  BOOST_CHECK_THROW(dem.intersect(cf, lv, 100), ConvergenceFailure);
  BOOST_CHECK_THROW(dem.intersect_start_length(cf, lv, 100, 29597.700365968903),
                    ConvergenceFailure);
}

BOOST_AUTO_TEST_CASE(intersect_resolution)
{
  // Bug hunt finding 35: a resolution of 0 never returned (the search
  // didn't move); NaN and negative ones weren't checked either.
  std::shared_ptr<CartesianFixed> p = Geodetic(45, 15, 700e3).convert_to_cf();
  const CartesianFixed& cf = *p;
  CartesianFixedLookVector lv(-cf.position[0], -cf.position[1],
                              -cf.position[2]);
  SimpleDem dem(100);
  BOOST_CHECK_SMALL(dem.intersect(cf, lv, 30)->height_reference_surface() - 100,
                    1.0);
  for(double r : {0.0, -30.0, std::nan(""), HUGE_VAL}) {
    BOOST_CHECK_THROW(dem.intersect(cf, lv, r), Exception);
    BOOST_CHECK_THROW(dem.intersect_start_length(cf, lv, r, 600e3), Exception);
  }
}

BOOST_AUTO_TEST_SUITE_END()
