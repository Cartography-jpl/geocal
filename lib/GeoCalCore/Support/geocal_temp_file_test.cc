#include "unit_test_support.h"
#include "geocal_temp_file.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(geocal_temp_file, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  std::string fname;
  {
    GeoCalTempFile tf;
    fname = tf.temp_fname();
    // Created empty, with a unique name.
    BOOST_CHECK(std::filesystem::exists(fname));
    BOOST_CHECK_EQUAL(static_cast<int>(std::filesystem::file_size(fname)), 0);
    GeoCalTempFile tf2;
    BOOST_CHECK(tf2.temp_fname() != fname);
    std::ofstream f(fname);
    f << "Hi there\n";
    BOOST_CHECK(std::filesystem::exists(fname));
  }
  BOOST_CHECK(!std::filesystem::exists(fname));
}

BOOST_AUTO_TEST_CASE(bad_temp_dir)
{
  // A TMPDIR that doesn't exist: the constructor throws.
  const char* old = getenv("TMPDIR");
  std::string old_val = old ? old : "";
  setenv("TMPDIR", "test_out/does_not_exist", 1);
  BOOST_CHECK_THROW(GeoCalTempFile(), std::exception);
  if(old)
    setenv("TMPDIR", old_val.c_str(), 1);
  else
    unsetenv("TMPDIR");
}

BOOST_AUTO_TEST_SUITE_END()
