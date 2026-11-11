#include "unit_test_support.h"
// serialize_shared_ptr.h a second time (geocal_serialize_support.h
// includes it too): checks its include guard.
#include "geocal_serialize_support.h"
#include "serialize_shared_ptr.h"
#include "generic_object_map.h"
#include "generic_object.h"
#include "geodetic.h"
#include "ecr.h"
#include <filesystem>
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

BOOST_AUTO_TEST_CASE(write_full_disk)
{
  // /dev/full accepts open and fails every write with "No space left on
  // device". Every write must throw, naming the file: a small archive
  // (written only when the file is closed) and a large one (written
  // during the archive), plain and .gz. Small archives used to
  // "succeed", and a gzip write error used to hang.
  if(!have_serialize_supported())
    return;
  if(!std::filesystem::exists("/dev/full")) {
    BOOST_TEST_MESSAGE("no /dev/full, skipped");
    return;
  }
  boost::shared_ptr<GenericObject> small(new Geodetic(10, 20, 30));
  boost::shared_ptr<GenericObjectMap> large(new GenericObjectMap);
  for(int i = 0; i < 20000; ++i)
    large->set_generic("a" + std::to_string(i),
                       boost::shared_ptr<Ecr>(new Ecr(i, i, i)));
  std::filesystem::create_directories("test_out");
  for(std::string f : {"test_out/full.xml", "test_out/full.xml.gz",
                       "test_out/full.bin", "test_out/full.bin.gz"}) {
    std::filesystem::create_symlink("/dev/full", f);
    const bool xml = (f.find(".xml") != std::string::npos);
    for(int i = 0; i < 2; ++i) {
      boost::shared_ptr<GenericObject> obj =
          (i == 0 ? small : boost::shared_ptr<GenericObject>(large));
      BOOST_TEST_CONTEXT(f << (i == 0 ? " small" : " large"))
      {
        BOOST_CHECK_EXCEPTION(
            xml ? serialize_write(f, obj) : serialize_write_binary(f, obj),
            std::runtime_error, [&](const std::runtime_error& e) {
              const std::string w = e.what();
              return w.find("Trouble writing file " + f) != std::string::npos &&
                     w.find("No space left on device") != std::string::npos;
            });
      }
    }
  }
}

BOOST_AUTO_TEST_CASE(write_unopenable_file)
{
  // A file in a directory that doesn't exist can't be opened. This used
  // to "succeed", writing nothing.
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<GenericObject> obj(new Geodetic(10, 20, 30));
  const std::string f = "test_out/no_such_dir/t.xml";
  BOOST_CHECK_EXCEPTION(serialize_write(f, obj), std::runtime_error,
                        [&](const std::runtime_error& e) {
                          const std::string w = e.what();
                          return w.find("Trouble opening file " + f +
                                        " for writing: No such file or "
                                        "directory") != std::string::npos;
                        });
  BOOST_CHECK(!std::filesystem::exists("test_out/no_such_dir"));
}

BOOST_AUTO_TEST_SUITE_END()
