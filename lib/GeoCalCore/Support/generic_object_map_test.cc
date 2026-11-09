#include "unit_test_support.h"
#include "generic_object_map.h"
#include "generic_object.h"
#include "geodetic.h"
#include "ecr.h"
#include <sstream>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(generic_object_map, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  GenericObjectMap m;
  BOOST_CHECK(m.keys().empty());
  BOOST_CHECK(!m.get_generic("a"));
  BOOST_CHECK(!m.get<Geodetic>("a"));
  boost::shared_ptr<Geodetic> g(new Geodetic(10, 20, 30));
  boost::shared_ptr<Ecr> e(new Ecr(1, 2, 3));
  m.set_generic("geo", g);
  m.set_generic("ecr", e);
  std::vector<std::string> k = m.keys();
  // std::map is ordered, so keys come out sorted
  BOOST_REQUIRE_EQUAL(k.size(), 2u);
  BOOST_CHECK_EQUAL(k[0], "ecr");
  BOOST_CHECK_EQUAL(k[1], "geo");
  BOOST_CHECK(m.get_generic("geo") == g);
  BOOST_CHECK(m.get<Geodetic>("geo") == g);
  BOOST_CHECK(m.get<Ecr>("ecr") == e);
  // Wrong type gives a null pointer, as does a missing key
  BOOST_CHECK(!m.get<Ecr>("geo"));
  BOOST_CHECK(!m.get<Geodetic>("missing"));
  // Setting again replaces
  boost::shared_ptr<Geodetic> g2(new Geodetic(-1, -2));
  m.set_generic("geo", g2);
  BOOST_CHECK(m.get<Geodetic>("geo") == g2);
  BOOST_CHECK_EQUAL(m.keys().size(), 2u);
  std::ostringstream os;
  os << m;
  BOOST_CHECK_EQUAL(os.str(), "GenericObjectMap");
}

BOOST_AUTO_TEST_CASE(version)
{
  BOOST_CHECK(!geocal_version().empty());
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  // The point of the map is that an object stored under two keys is
  // still a single object after a round trip.
  boost::shared_ptr<GenericObjectMap> m(new GenericObjectMap);
  boost::shared_ptr<Geodetic> g(new Geodetic(10, 20, 30));
  boost::shared_ptr<Ecr> e(new Ecr(1, 2, 3));
  m->set_generic("geo", g);
  m->set_generic("geo_again", g);
  m->set_generic("ecr", e);
  std::string d = serialize_write_string(m);
  boost::shared_ptr<GenericObjectMap> mr =
      serialize_read_string<GenericObjectMap>(d);
  BOOST_REQUIRE_EQUAL(mr->keys().size(), 3u);
  boost::shared_ptr<Geodetic> gr = mr->get<Geodetic>("geo");
  BOOST_REQUIRE(gr);
  BOOST_CHECK(gr == mr->get<Geodetic>("geo_again"));
  BOOST_CHECK(gr != g);
  BOOST_CHECK_CLOSE(gr->latitude(), 10, 1e-8);
  BOOST_CHECK_CLOSE(gr->longitude(), 20, 1e-8);
  BOOST_CHECK_CLOSE(gr->height_reference_surface(), 30, 1e-8);
  boost::shared_ptr<Ecr> er = mr->get<Ecr>("ecr");
  BOOST_REQUIRE(er);
  BOOST_CHECK_CLOSE(er->position[2], 3, 1e-8);
}

BOOST_AUTO_TEST_SUITE_END()
