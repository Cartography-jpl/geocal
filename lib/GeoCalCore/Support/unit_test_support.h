#pragma once
#include "global_fixture.h"
#include "serialize_function.h"
#include <boost/test/unit_test.hpp>
#include <boost/test/tools/floating_point_comparison.hpp>
#include <locale>
#include <memory>
#include <string>

//-----------------------------------------------------------------------
/// Check for two matrixes being equal
//-----------------------------------------------------------------------

#define BOOST_CHECK_MATRIX_CLOSE_TOL(A, B, tol)                                \
  BOOST_CHECK_LT(max(abs((A) - (B))), tol)
#define BOOST_CHECK_MATRIX_CLOSE(A, B) BOOST_CHECK_MATRIX_CLOSE_TOL(A, B, 1e-8)

//-----------------------------------------------------------------------
/// While it exists, the C++ global locale has a decimal comma and a
/// thousands separator ("1.000,5"), as an application that sets a German
/// locale with std::locale::global would have. Made from a facet, so it
/// needs no locale installed on the machine. New streams take it, so code
/// that formats or parses numbers in a stream it makes sees it.
//-----------------------------------------------------------------------

class GlobalDecimalCommaLocale {
public:
  GlobalDecimalCommaLocale()
    : old_(std::locale::global(std::locale(std::locale::classic(), new Punct)))
  {
  }
  GlobalDecimalCommaLocale(const GlobalDecimalCommaLocale&) = delete;
  GlobalDecimalCommaLocale& operator=(const GlobalDecimalCommaLocale&) = delete;
  ~GlobalDecimalCommaLocale() { std::locale::global(old_); }
private:
  struct Punct : std::numpunct<char> {
    char do_decimal_point() const override { return ','; }
    char do_thousands_sep() const override { return '.'; }
    std::string do_grouping() const override { return "\3"; }
  };
  std::locale old_;
};
