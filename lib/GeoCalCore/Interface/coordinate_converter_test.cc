#include "unit_test_support.h"
#include <numbers>
#include "coordinate_converter.h"
#include "geodetic.h"
#include "ecr.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(geodetic_converter, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  GeodeticConverter gc;
  boost::shared_ptr<GroundCoordinate> gp =
      gc.convert_from_coordinate(40, 30, 50);
  Geodetic g(*gp);
  BOOST_CHECK_CLOSE(g.latitude(), 30.0, 1e-4);
  BOOST_CHECK_CLOSE(g.longitude(), 40.0, 1e-4);
  BOOST_CHECK_CLOSE(g.height_reference_surface(), 50.0, 1e-4);
  Ecr g_ecr(g);
  double x, y, height;
  gc.convert_to_coordinate(g_ecr, x, y, height);
  BOOST_CHECK_CLOSE(y, 30.0, 1e-4);
  BOOST_CHECK_CLOSE(x, 40.0, 1e-4);
  BOOST_CHECK_CLOSE(height, 50.0, 1e-4);
  GeodeticConverter gc2;
  BOOST_CHECK(gc.is_same(gc2));
}

BOOST_AUTO_TEST_CASE(all_converters)
{
  // Each converter: x, y in its own units; check round trip through a
  // ground coordinate, and that the ground coordinate is the right place.
  // Point at latitude 30, longitude -100 (260 on a 0 to 360 scale), 50 m.
  Geodetic g(30, -100, 50);
  Ecr e(g);
  GeodeticConverter c1;
  Geodetic360Converter c2;
  GeodeticRadianConverter c3;
  GeodeticRadian2piConverter c4;
  const double d2r = std::numbers::pi / 180.0;
  double x, y, h;
  c1.convert_to_coordinate(e, x, y, h);
  BOOST_CHECK_CLOSE(x, -100.0, 1e-6);
  BOOST_CHECK_CLOSE(y, 30.0, 1e-6);
  BOOST_CHECK_CLOSE(h, 50.0, 1e-4);
  c1.convert_to_coordinate(g, x, y, h);
  BOOST_CHECK_CLOSE(x, -100.0, 1e-8);
  c2.convert_to_coordinate(e, x, y, h);
  BOOST_CHECK_CLOSE(x, 260.0, 1e-6);
  BOOST_CHECK_CLOSE(y, 30.0, 1e-6);
  c2.convert_to_coordinate(g, x, y, h);
  BOOST_CHECK_CLOSE(x, 260.0, 1e-6);
  BOOST_CHECK_CLOSE(h, 50.0, 1e-8);
  c3.convert_to_coordinate(e, x, y, h);
  BOOST_CHECK_CLOSE(x, -100.0 * d2r, 1e-6);
  BOOST_CHECK_CLOSE(y, 30.0 * d2r, 1e-6);
  c3.convert_to_coordinate(g, x, y, h);
  BOOST_CHECK_CLOSE(x, -100.0 * d2r, 1e-8);
  BOOST_CHECK_CLOSE(y, 30.0 * d2r, 1e-8);
  c4.convert_to_coordinate(e, x, y, h);
  BOOST_CHECK_CLOSE(x, 260.0 * d2r, 1e-6);
  BOOST_CHECK_CLOSE(y, 30.0 * d2r, 1e-6);
  c4.convert_to_coordinate(g, x, y, h);
  BOOST_CHECK_CLOSE(x, 260.0 * d2r, 1e-6);
  BOOST_CHECK_CLOSE(y, 30.0 * d2r, 1e-6);
  // Round trips
  std::vector<CoordinateConverter*> cv = {&c1, &c2, &c3, &c4};
  for(auto c : cv) {
    c->convert_to_coordinate(g, x, y, h);
    boost::shared_ptr<GroundCoordinate> gp =
        c->convert_from_coordinate(x, y, h);
    BOOST_CHECK(distance(*gp, g) < 1e-4);
    BOOST_CHECK_EQUAL(c->naif_code(), 399);
    BOOST_CHECK(c->is_same(*c));
    BOOST_CHECK(!c->print_to_string().empty());
    // Convert via GroundCoordinate version
    double x2, y2, h2;
    c->convert_to_coordinate(static_cast<const GroundCoordinate&>(e), x2, y2,
                             h2);
    BOOST_CHECK_CLOSE(x2, x, 1e-6);
    BOOST_CHECK_CLOSE(y2, y, 1e-6);
  }
  // Converters of different type are not the same
  for(size_t i = 0; i < cv.size(); ++i)
    for(size_t j = 0; j < cv.size(); ++j)
      BOOST_CHECK_EQUAL(cv[i]->is_same(*cv[j]), i == j);
  // create converts to the type of this system
  boost::shared_ptr<GroundCoordinate> cr = c2.create(e);
  BOOST_CHECK(distance(*cr, g) < 1e-4);
  BOOST_CHECK(boost::dynamic_pointer_cast<Geodetic360>(cr));
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<CoordinateConverter> gc(new GeodeticConverter());
  std::string d = serialize_write_string(gc);
  if(false)
    std::cerr << d;
  boost::shared_ptr<CoordinateConverter> gcr =
      serialize_read_string<CoordinateConverter>(d);
  BOOST_CHECK(gcr->is_same(*gc));
}

BOOST_AUTO_TEST_SUITE_END()
