#include "unit_test_support.h"
#include "geocal_exception.h"
#include <limits>
#include <sstream>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(geocal_exception, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  Exception e("test");
  BOOST_CHECK(std::string(e.what()) == "test");
  Exception e2;
  e2 << "Test " << 5;
  BOOST_CHECK(std::string(e2.what()) == "Test 5");
}

BOOST_AUTO_TEST_CASE(range)
{
  range_check(2, 1, 3);
  try {
    range_check(4, 1, 3);
    BOOST_ERROR("Should have thrown exception");
  } catch(const Exception& e) {
    BOOST_CHECK(true);
  }
  try {
    range_check(0, 1, 3);
    BOOST_ERROR("Should have thrown exception");
  } catch(const Exception& e) {
    BOOST_CHECK(true);
  }
  range_min_check(4, 1);
  try {
    range_min_check(0, 1);
    BOOST_ERROR("Should have thrown exception");
  } catch(const Exception& e) {
    BOOST_CHECK(true);
  }
  range_max_check(4, 5);
  try {
    range_max_check(6, 5);
    BOOST_ERROR("Should have thrown exception");
  } catch(const Exception& e) {
    BOOST_CHECK(true);
  }
}

BOOST_AUTO_TEST_CASE(copy_and_print)
{
  Exception e("message");
  e << " more " << 3.5;
  Exception e2(e);
  BOOST_CHECK_EQUAL(std::string(e2.what()), "message more 3.5");
  // The copy is independent of the original
  e2 << "!";
  BOOST_CHECK_EQUAL(std::string(e.what()), "message more 3.5");
  BOOST_CHECK_EQUAL(std::string(e2.what()), "message more 3.5!");
  std::ostringstream os;
  os << e;
  BOOST_CHECK(os.str().find("GeoCal Exception:") != std::string::npos);
  BOOST_CHECK(os.str().find("message more 3.5") != std::string::npos);
  BOOST_CHECK(os.str().find("Backtrace:") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(short_message)
{
  // The message stream used to be seeded with "blah" and written over,
  // so messages shorter than 4 characters kept the tail ("Alah").
  BOOST_CHECK_EQUAL(std::string(Exception("A").what()), "A");
  Exception e("A");
  e << "b";
  BOOST_CHECK_EQUAL(std::string(e.what()), "Ab");
  Exception e2(e);
  e2 << "c";
  BOOST_CHECK_EQUAL(std::string(e2.what()), "Abc");
}

BOOST_AUTO_TEST_CASE(derived_exceptions)
{
  // All of the derived classes are Exceptions, so they can be caught as
  // the base.
  BOOST_CHECK_THROW(throw ConvergenceFailure("no converge"), Exception);
  BOOST_CHECK_THROW(throw NoCoverage("none"), Exception);
  BOOST_CHECK_THROW(throw MetadataMissing("missing"), Exception);
  BOOST_CHECK_EQUAL(std::string(NoCoverage("none").what()), "none");
  BOOST_CHECK_EQUAL(std::string(MetadataMissing("missing").what()), "missing");
  VicarException v(42, "vicar failed");
  BOOST_CHECK(std::string(v.what()).find("vicar failed") != std::string::npos);
  BOOST_CHECK(std::string(v.what()).find("Vicar Status Code: 42") !=
              std::string::npos);
  BOOST_CHECK(std::string(VicarNotAvailableException().what()).find("VICAR") !=
              std::string::npos);
  BOOST_CHECK(std::string(SpiceNotAvailableException().what()).find("SPICE") !=
              std::string::npos);
  BOOST_CHECK(std::string(SdpNotAvailableException().what()).find("SDP") !=
              std::string::npos);
  BOOST_CHECK(std::string(GdalNotAvailableException().what()).find("GDAL") !=
              std::string::npos);
}

BOOST_AUTO_TEST_CASE(range_inclusive_and_nan)
{
  // Inclusive check allows the upper bound, exclusive doesn't
  range_check_inclusive(3, 1, 3);
  range_check_inclusive(1, 1, 3);
  BOOST_CHECK_THROW(range_check_inclusive(4, 1, 3), Exception);
  BOOST_CHECK_THROW(range_check_inclusive(0, 1, 3), Exception);
  BOOST_CHECK_THROW(range_check(3, 1, 3), Exception);
  BOOST_CHECK_THROW(range_max_check(5, 5), Exception);
  // NaN is always out of range, for floating types
  double nan = std::numeric_limits<double>::quiet_NaN();
  float nanf = std::numeric_limits<float>::quiet_NaN();
  long double nanl = std::numeric_limits<long double>::quiet_NaN();
  BOOST_CHECK(nancheck(nan));
  BOOST_CHECK(nancheck(nanf));
  BOOST_CHECK(nancheck(nanl));
  BOOST_CHECK(!nancheck(1.0));
  BOOST_CHECK(!nancheck(7));
  BOOST_CHECK_THROW(range_check(nan, 0.0, 1.0), Exception);
  BOOST_CHECK_THROW(range_check_inclusive(nan, 0.0, 1.0), Exception);
  BOOST_CHECK_THROW(range_min_check(nan, 0.0), Exception);
  BOOST_CHECK_THROW(range_max_check(nan, 1.0), Exception);
  // The message identifies the value and limits
  try {
    range_check(5.5, 1.0, 3.0);
    BOOST_ERROR("Should have thrown exception");
  } catch(const Exception& e) {
    std::string w = e.what();
    BOOST_CHECK(w.find("5.5") != std::string::npos);
    BOOST_CHECK(w.find("Minimum allowed: 1") != std::string::npos);
    BOOST_CHECK(w.find("Maximum allowed: 3") != std::string::npos);
  }
}

BOOST_AUTO_TEST_CASE(gsl_check)
{
  gsl_check(0);
  BOOST_CHECK_THROW(gsl_check(GSL_EDOM), Exception);
  try {
    gsl_check(GSL_EDOM);
  } catch(const Exception& e) {
    BOOST_CHECK(std::string(e.what()).find("GSL error") != std::string::npos);
  }
  // Turning off the abort handler is safe to call repeatedly
  no_gsl_abort();
  no_gsl_abort();
}

BOOST_AUTO_TEST_SUITE_END()
