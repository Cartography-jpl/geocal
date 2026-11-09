#include "unit_test_support.h"
#include "dir_change.h"
#include <boost/filesystem.hpp>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(dir_change, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  boost::filesystem::path start = boost::filesystem::current_path();
  {
    DirChange dc("test_out");
    BOOST_CHECK(boost::filesystem::current_path() == start / "test_out");
    {
      // Nested change, and back
      DirChange dc2("..");
      BOOST_CHECK(boost::filesystem::current_path() == start);
    }
    BOOST_CHECK(boost::filesystem::current_path() == start / "test_out");
  }
  // Destructor changes back
  BOOST_CHECK(boost::filesystem::current_path() == start);
}

BOOST_AUTO_TEST_CASE(failure)
{
  boost::filesystem::path start = boost::filesystem::current_path();
  BOOST_CHECK_THROW(DirChange("test_out/this_directory_does_not_exist"),
                    Exception);
  // A failed change leaves us where we were, and doesn't leak anything
  BOOST_CHECK(boost::filesystem::current_path() == start);
  BOOST_CHECK_THROW(DirChange("unit_test_data/not_a_directory_xyz"), Exception);
  BOOST_CHECK(boost::filesystem::current_path() == start);
}

BOOST_AUTO_TEST_SUITE_END()
