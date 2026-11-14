#include "unit_test_support.h"
#include "geocal_exception.h"
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string_view>
#include <type_traits>
// GEOCAL_HAVE_STD_STACKTRACE (not in the installed geocal_config.h).
#include "geocal_build_config.h"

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
  BOOST_CHECK(os.str().contains("GeoCal Exception:"));
  BOOST_CHECK(os.str().contains("message more 3.5"));
  BOOST_CHECK(os.str().contains("Backtrace:"));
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
  BOOST_CHECK(std::string(v.what()).contains("vicar failed"));
  BOOST_CHECK(std::string(v.what()).contains("Vicar Status Code: 42"));
  BOOST_CHECK(
      std::string(VicarNotAvailableException().what()).contains("VICAR"));
  BOOST_CHECK(
      std::string(SpiceNotAvailableException().what()).contains("SPICE"));
  BOOST_CHECK(std::string(SdpNotAvailableException().what()).contains("SDP"));
  BOOST_CHECK(std::string(GdalNotAvailableException().what()).contains("GDAL"));
}

BOOST_AUTO_TEST_CASE(long_chain)
{
  // operator<< is a free function so long chains compile quickly with
  // gcc's -fsanitize=vptr (see geocal_exception.h). A chain like the
  // range errors in memory_raster_image_float.cc, 22 << long.
  int lstart = 1, sstart = 2, nline = 3, nsamp = 4, nl = 5, ns = 6;
  Exception e;
  e << "Data out of range\n"
    << "  Lstart: " << lstart << "\n"
    << "  Sstart: " << sstart << "\n"
    << "  Nline:  " << nline << "\n"
    << "  Nsamp:  " << nsamp << "\n"
    << "  Raster number line: " << nl << "\n"
    << "  Raster number sample: " << ns << "\n"
    << "  End\n";
  BOOST_CHECK_EQUAL(std::string(e.what()),
                    "Data out of range\n  Lstart: 1\n  Sstart: 2\n"
                    "  Nline:  3\n  Nsamp:  4\n  Raster number line: 5\n"
                    "  Raster number sample: 6\n  End\n");
  // append is the same as <<
  Exception e2;
  e2.append("a").append(1);
  e2 << 2.5;
  BOOST_CHECK_EQUAL(std::string(e2.what()), "a12.5");
  // << on a derived class, which then is still thrown as that class.
  NoCoverage nc("none");
  nc << " here " << 3;
  BOOST_CHECK_EQUAL(std::string(nc.what()), "none here 3");
  BOOST_CHECK_THROW(throw nc, NoCoverage);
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
    BOOST_CHECK(w.contains("5.5"));
    BOOST_CHECK(w.contains("Minimum allowed: 1"));
    BOOST_CHECK(w.contains("Maximum allowed: 3"));
  }
}

BOOST_AUTO_TEST_CASE(gsl_check_status)
{
  gsl_check(0);
  BOOST_CHECK_THROW(gsl_check(GSL_EDOM), Exception);
  try {
    gsl_check(GSL_EDOM);
  } catch(const Exception& e) {
    BOOST_CHECK(std::string(e.what()).contains("GSL error"));
  }
  // Turning off the abort handler is safe to call repeatedly
  no_gsl_abort();
  no_gsl_abort();
}

BOOST_AUTO_TEST_CASE(range_check_types)
{
  // T comes from the value; the limits convert to it.
  std::size_t n = 3;
  BOOST_CHECK_NO_THROW(range_check(n, 0, 10));
  BOOST_CHECK_THROW(range_check(n, 0, 3), Exception);
  // The one-sided checks keep their trailing newline.
  try {
    range_min_check(-1, 0);
    BOOST_FAIL("range_min_check should have thrown");
  } catch(const Exception& e) {
    std::string w = e.what();
    BOOST_CHECK(w.ends_with("Minimum allowed: 0\n"));
  }
  // A NaN is out of range
  BOOST_CHECK_THROW(range_check(std::nan(""), 0.0, 1.0), Exception);
  BOOST_CHECK_THROW(range_min_check(std::nan(""), 0.0), Exception);
  // The message gives the caller's file and line
  try {
    range_check(5, 0, 3);
    BOOST_FAIL("range_check should have thrown");
  } catch(const Exception& e) {
    BOOST_CHECK(std::string(e.what()).contains("geocal_exception_test.cc"));
  }
}

BOOST_AUTO_TEST_CASE(format_constructor)
{
  Exception e("x = {}, y = {:.2f}, s = {}", 1, 2.5, "str");
  BOOST_CHECK_EQUAL(std::string(e.what()), "x = 1, y = 2.50, s = str");
  // With no arguments the string is used as is, not as a format string.
  Exception e2("{} 100% literal");
  BOOST_CHECK_EQUAL(std::string(e2.what()), "{} 100% literal");
  // << still appends after the format constructor.
  e << " more";
  BOOST_CHECK_EQUAL(std::string(e.what()), "x = 1, y = 2.50, s = str more");
  try {
    throw Exception("Line {} out of range [0, {})", 10, 5);
  } catch(const std::exception& ex) {
    BOOST_CHECK_EQUAL(std::string(ex.what()), "Line 10 out of range [0, 5)");
  }
  // A Printable object as a format argument. Compare with the same
  // object: its print includes the stack trace, which in a debug build
  // has line numbers, so a second Exception("inner") on another line
  // prints differently.
  Exception inner("inner");
  Exception e3("{}", inner);
  BOOST_CHECK_EQUAL(std::string(e3.what()), inner.print_to_string());
}

BOOST_AUTO_TEST_CASE(manipulators)
{
  // Stream state carries over between <<, as on a stream.
  Exception e;
  e << std::setprecision(3) << 3.14159 << " " << 2.71828;
  BOOST_CHECK_EQUAL(std::string(e.what()), "3.14 2.72");
  Exception e2;
  e2 << std::hex << 255 << " " << 16 << std::dec << " " << 16;
  BOOST_CHECK_EQUAL(std::string(e2.what()), "ff 10 16");
  Exception e3;
  e3 << "[" << std::setw(4) << 7 << "]" << std::setfill('0') << std::setw(3)
     << 5;
  BOOST_CHECK_EQUAL(std::string(e3.what()), "[   7]005");
  // The defaults are a fresh stream's.
  Exception e4;
  e4 << 1.0 / 3 << " " << true;
  BOOST_CHECK_EQUAL(std::string(e4.what()), "0.333333 1");
}

BOOST_AUTO_TEST_CASE(source_location)
{
  int line = __LINE__ + 1;
  Exception e("x");
  BOOST_CHECK_EQUAL(e.source_location().line(), line);
  BOOST_CHECK(std::string_view(e.source_location().file_name())
                  .ends_with("geocal_exception_test.cc"));
  line = __LINE__ + 1;
  Exception e2("x = {}", 1);
  BOOST_CHECK_EQUAL(e2.source_location().line(), line);
  BOOST_CHECK(std::string_view(e2.source_location().file_name())
                  .ends_with("geocal_exception_test.cc"));
  line = __LINE__ + 1;
  Exception e3;
  BOOST_CHECK_EQUAL(e3.source_location().line(), line);
  // A copy keeps the original location.
  Exception e4(e2); // NOLINT(performance-unnecessary-copy-initialization)
  BOOST_CHECK_EQUAL(e4.source_location().line(), e2.source_location().line());
}

BOOST_AUTO_TEST_CASE(stacktrace)
{
  BOOST_CHECK(Exception::capture_stacktrace());
  Exception e("x");
  std::string st = e.stacktrace();
  BOOST_CHECK(!st.empty());
  BOOST_CHECK(st.starts_with(" 0# "));
  // A copy has the same stack trace.
  Exception e2(e); // NOLINT(performance-unnecessary-copy-initialization)
  BOOST_CHECK_EQUAL(e2.stacktrace(), st);
  // Turned off, nothing is captured. Restore the default afterwards.
  Exception::capture_stacktrace(false);
  Exception e3("x");
  Exception::capture_stacktrace(true);
  BOOST_CHECK_EQUAL(e3.stacktrace(), "");
  BOOST_CHECK(!Exception("y").stacktrace().empty());
}

#ifdef GEOCAL_HAVE_STD_STACKTRACE
// Only std::stacktrace gives file and line (the Boost.Stacktrace fallback
// has addresses and exported names), and only for code with debug
// information. The library may have it while this program doesn't, or the
// other way round, so each frame is checked only if it has a file.
BOOST_AUTO_TEST_CASE(stacktrace_source_file)
{
  Exception e("x");
  std::istringstream is(e.stacktrace());
  bool found_test = false;
  for(std::string line; std::getline(is, line);) {
    if(line.contains("stacktrace_source_file")) {
      found_test = true;
      if(line.contains(" at "))
        BOOST_CHECK_MESSAGE(line.contains("geocal_exception_test.cc:"), line);
    }
    if(line.contains("Exception::Exception") && line.contains(" at "))
      BOOST_CHECK_MESSAGE(line.contains("geocal_exception.h:"), line);
  }
  // This test is on the stack, with or without a file.
  BOOST_CHECK(found_test);
}
#endif

BOOST_AUTO_TEST_CASE(copy_shares_message)
{
  // Copying can't throw (the data is shared), and appending to a copy
  // doesn't change the original (copy on write).
  static_assert(std::is_nothrow_copy_constructible_v<Exception> &&
                std::is_nothrow_copy_assignable_v<Exception>);
  Exception e("first");
  Exception e2 = e;
  BOOST_CHECK(e2.what() == e.what());
  e2 << " second";
  BOOST_CHECK_EQUAL(std::string(e.what()), "first");
  BOOST_CHECK_EQUAL(std::string(e2.what()), "first second");
  // A move copies, so the moved-from exception still works.
  Exception e3 = std::move(e2); // NOLINT(performance-move-const-arg)
  BOOST_CHECK_EQUAL(std::string(e3.what()), "first second");
  BOOST_CHECK_EQUAL(std::string(e2.what()), "first second"); // NOLINT
}

BOOST_AUTO_TEST_SUITE_END()
