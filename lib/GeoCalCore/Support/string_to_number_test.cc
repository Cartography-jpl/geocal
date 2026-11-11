#include "unit_test_support.h"
#include "string_to_number.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(string_to_number, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  // Like atof/atoi: leading whitespace, trailing text ignored
  BOOST_CHECK_CLOSE(parse_double("1.5"), 1.5, 1e-12);
  BOOST_CHECK_CLOSE(parse_double("  -2.5E+01 "), -25.0, 1e-12);
  BOOST_CHECK_CLOSE(parse_double(std::string("3.25,4")), 3.25, 1e-12);
  BOOST_CHECK_EQUAL(parse_int(" 42"), 42);
  BOOST_CHECK_EQUAL(parse_int("-7 lines"), -7);
  BOOST_CHECK_EQUAL(parse_int(std::string("12345")), 12345);
  BOOST_CHECK_EQUAL(parse_long_long("123456789012"), 123456789012LL);
  // But not a number at all is an error, where atof/atoi give 0
  BOOST_CHECK_THROW(parse_double(""), Exception);
  BOOST_CHECK_THROW(parse_double("abc"), Exception);
  BOOST_CHECK_THROW(parse_int("x1"), Exception);
  BOOST_CHECK_THROW(parse_long_long("  "), Exception);
  // Out of range
  BOOST_CHECK_THROW(parse_int("123456789012"), Exception);
  BOOST_CHECK_THROW(parse_long_long("123456789012345678901234567890"),
                    Exception);
}

BOOST_AUTO_TEST_SUITE_END()
