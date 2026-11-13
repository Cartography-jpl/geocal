#include "unit_test_support.h"
#include "geocal_temp_file.h"
#include "dir_change.h"
#include <boost/filesystem.hpp>
#include <fstream>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(geocal_temp_file, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  std::string fname;
  {
    GeoCalTempFile tf;
    fname = tf.temp_fname();
    std::ofstream f(fname);
    f << "Hi there\n";
    BOOST_CHECK(boost::filesystem::exists(fname));
  }
  BOOST_CHECK(!boost::filesystem::exists(fname));
}

// DirChange: changes directory and back, and a failed change doesn't leak
// the directory handle (it used to). (The destructor used to throw if it
// couldn't change back, which terminates the program; it reports to
// stderr now. That path can't easily be triggered in a test.)
BOOST_AUTO_TEST_CASE(dir_change)
{
  namespace fs = boost::filesystem;
  fs::create_directories("test_out/dir_change_sub");
  fs::path start = fs::current_path();
  {
    DirChange d("test_out/dir_change_sub");
    BOOST_CHECK(fs::current_path() == fs::canonical(start / "test_out/dir_change_sub"));
  }
  BOOST_CHECK(fs::current_path() == start);
  int nfd_before = 0, nfd_after = 0;
  for(fs::directory_iterator i("/proc/self/fd"); i != fs::directory_iterator(); ++i)
    ++nfd_before;
  for(int k = 0; k < 5; ++k)
    BOOST_CHECK_THROW(DirChange d("test_out/no_such_directory"), Exception);
  for(fs::directory_iterator i("/proc/self/fd"); i != fs::directory_iterator(); ++i)
    ++nfd_after;
  BOOST_CHECK_EQUAL(nfd_after, nfd_before);
}

BOOST_AUTO_TEST_SUITE_END()

