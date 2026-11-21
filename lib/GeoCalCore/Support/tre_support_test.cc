#include "unit_test_support.h"
#include "tre_support.h"
#include <sstream>
#include <cmath>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(tre_support, GlobalFixture)

BOOST_AUTO_TEST_CASE(str_check_size_test)
{
  BOOST_CHECK_EQUAL(str_check_size(std::format("{:05d}", 42), 5), "00042");
  BOOST_CHECK_EQUAL(str_check_size(std::format("{:+8.3f}", 1.5), 8),
                    "  +1.500");
  BOOST_CHECK_THROW(str_check_size(std::format("{:05d}", 42), 4), Exception);
  BOOST_CHECK_THROW(str_check_size(std::format("{:d}", 123456), 5), Exception);
}

BOOST_AUTO_TEST_CASE(read_size_test)
{
  std::istringstream is("0042 1.25  abc  7  ");
  BOOST_CHECK_EQUAL(read_size<int>(is, 4), 42);
  // The space in front means it isn't a valid number without trimming
  BOOST_CHECK_THROW(read_size<double>(is, 5), Exception);
  std::istringstream is2(" 1.25  abc");
  BOOST_CHECK_CLOSE(read_size<double>(is2, 5, true), 1.25, 1e-10);
  std::istringstream is3("12");
  // Not enough data
  BOOST_CHECK_THROW(read_size<int>(is3, 5), Exception);
  std::istringstream is4(" 12 ");
  BOOST_CHECK_EQUAL(read_size<int>(is4, 4, true), 12);
}

BOOST_AUTO_TEST_CASE(read_count_test)
{
  std::istringstream is("042000-01");
  BOOST_CHECK_EQUAL(read_count(is, 3, "number of things"), 42);
  BOOST_CHECK_EQUAL(read_count(is, 3, "number of things"), 0);
  try {
    read_count(is, 3, "number of things");
    BOOST_FAIL("Should have thrown");
  } catch(const Exception& e) {
    BOOST_CHECK_EQUAL(std::string(e.what()),
                      "Negative number of things in TRE: -1");
  }
}

BOOST_AUTO_TEST_CASE(read_size_optional)
{
  std::istringstream is("1.5       12  ");
  std::optional<double> d = read_size<std::optional<double>>(is, 3);
  BOOST_REQUIRE(d);
  BOOST_CHECK_CLOSE(d.value_or(-1), 1.5, 1e-10);
  // All spaces is missing
  std::optional<double> d2 = read_size<std::optional<double>>(is, 7);
  BOOST_CHECK(!d2);
  std::optional<int> i = read_size<std::optional<int>>(is, 2);
  BOOST_REQUIRE(i);
  BOOST_CHECK_EQUAL(i.value_or(-1), 12);
  std::optional<int> i2 = read_size<std::optional<int>>(is, 2);
  BOOST_CHECK(!i2);
  // Trim version
  std::istringstream is2(" 3.5 ");
  std::optional<double> d3 = read_size<std::optional<double>>(is2, 5, true);
  BOOST_REQUIRE(d3);
  BOOST_CHECK_CLOSE(d3.value_or(-1), 3.5, 1e-10);
  std::istringstream is3("  7  ");
  std::optional<int> i3 = read_size<std::optional<int>>(is3, 5, true);
  BOOST_REQUIRE(i3);
  BOOST_CHECK_EQUAL(i3.value_or(-1), 7);
  std::istringstream is4(" 1");
  BOOST_CHECK_THROW(read_size<std::optional<int>>(is4, 5), Exception);
  BOOST_CHECK_THROW(read_size<std::optional<double>>(is4, 5), Exception);
}

BOOST_AUTO_TEST_CASE(read_size_nan_test)
{
  std::istringstream is("2.5         -4.5 ");
  BOOST_CHECK_CLOSE(read_size_nan(is, 3), 2.5, 1e-10);
  // Missing is NaN
  BOOST_CHECK(std::isnan(read_size_nan(is, 6)));
  BOOST_CHECK(std::isnan(read_size_nan(is, 3)));
  BOOST_CHECK_CLOSE(read_size_nan(is, 5, true), -4.5, 1e-10);
  std::istringstream is2("1");
  BOOST_CHECK_THROW(read_size_nan(is2, 5), Exception);
}

BOOST_AUTO_TEST_CASE(check_end_of_stream_test)
{
  std::istringstream at_end("");
  BOOST_CHECK_NO_THROW(check_end_of_stream(at_end));
  // The message has what is left in the stream, and only that (it used
  // to print the rest of a 100 character buffer too).
  std::istringstream more("XYZ");
  BOOST_CHECK_EXCEPTION(
      check_end_of_stream(more), Exception, [](const Exception& e) {
        return std::string(e.what()).contains("Stuff: 'XYZ'\n");
      });
}

BOOST_AUTO_TEST_SUITE_END()
