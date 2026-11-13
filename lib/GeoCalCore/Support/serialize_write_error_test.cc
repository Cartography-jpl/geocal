#include "unit_test_support.h"
#include "generic_object_map.h"
#include "geodetic.h"
#include "ecr.h"
#include <boost/filesystem.hpp>
#include <stdexcept>

using namespace GeoCal;

// Archive writes report open and write errors (backport of develop_2_0's
// tests, in generic_object_map_test.cc there).

BOOST_FIXTURE_TEST_SUITE(serialize_write_error, GlobalFixture)

BOOST_AUTO_TEST_CASE(write_full_disk)
{
  // /dev/full accepts open and fails every write with "No space left on
  // device". Every write must throw, naming the file: a small archive
  // (written only when the file is closed) and a large one (written
  // during the archive), plain and .gz. Small archives used to
  // "succeed", and a gzip write error used to hang.
  if(!have_serialize_supported())
    return;
  if(!boost::filesystem::exists("/dev/full")) {
    BOOST_TEST_MESSAGE("no /dev/full, skipped");
    return;
  }
  boost::shared_ptr<GenericObject> small(new Geodetic(10, 20, 30));
  boost::shared_ptr<GenericObjectMap> large(new GenericObjectMap);
  for(int i = 0; i < 20000; ++i)
    large->set_generic("a" + std::to_string(i),
                       boost::shared_ptr<Ecr>(new Ecr(i, i, i)));
  boost::filesystem::create_directories("test_out");
  const char* fl[] = {"test_out/full.xml", "test_out/full.xml.gz",
		      "test_out/full.bin", "test_out/full.bin.gz"};
  for(const char* fc : fl) {
    std::string f(fc);
    boost::filesystem::remove(f);
    boost::filesystem::create_symlink("/dev/full", f);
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
    boost::filesystem::remove(f);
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
  BOOST_CHECK(!boost::filesystem::exists("test_out/no_such_dir"));
}

BOOST_AUTO_TEST_CASE(write_and_read_back)
{
  // Normal writes still work, plain and .gz
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<Geodetic> obj(new Geodetic(10, 20, 30));
  const char* fl[] = {"test_out/swe.xml", "test_out/swe.xml.gz",
		      "test_out/swe.bin", "test_out/swe.bin.gz"};
  for(const char* fc : fl) {
    std::string f(fc);
    if(f.find(".xml") != std::string::npos)
      serialize_write(f, obj);
    else
      serialize_write_binary(f, obj);
    BOOST_CHECK(boost::filesystem::file_size(f) > 0);
    // In 1.28 serialize_read reads only xml archives
    if(f.find(".xml") != std::string::npos) {
      boost::shared_ptr<Geodetic> r = serialize_read<Geodetic>(f);
      BOOST_CHECK_CLOSE(r->latitude(), 10.0, 1e-8);
      BOOST_CHECK_CLOSE(r->height_reference_surface(), 30.0, 1e-8);
    }
  }
}

BOOST_AUTO_TEST_SUITE_END()
