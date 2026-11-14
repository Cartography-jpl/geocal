#include "unit_test_support.h"
#include "tre_support.h"
#include <sstream>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(tre_support, GlobalFixture)

BOOST_AUTO_TEST_CASE(check_end_of_stream_test)
{
  std::istringstream at_end("");
  BOOST_CHECK_NO_THROW(check_end_of_stream(at_end));
  // The message has what is left in the stream, and only that (it used
  // to print the rest of a 100 character buffer too).
  std::istringstream more("XYZ");
  BOOST_CHECK_EXCEPTION(
      check_end_of_stream(more), Exception, [](const Exception& e) {
        return std::string(e.what()).find("Stuff: 'XYZ'\n") !=
               std::string::npos;
      });
}

BOOST_AUTO_TEST_SUITE_END()
