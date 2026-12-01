#include "unit_test_support.h"
#include "rational_fit.h"
#include "geocal_linear_algebra.h"
#include "geocal_exception.h"
#include <cmath>

using namespace GeoCal;
using namespace blitz;

namespace {
// The linearized fit matrix of a one dimensional rational fit v = N / D,
// N with terms 1, x, x^2, x^3 and D with x, x^2, x^3 (constant 1), at n
// points x in [-1, 1].
void fit_matrix(const Array<double, 1>& X, const Array<double, 1>& V,
                Array<double, 2>& Jac)
{
  Jac.resize(X.rows(), 7);
  for(int i = 0; i < X.rows(); ++i) {
    for(int j = 0; j < 4; ++j)
      Jac(i, j) = std::pow(X(i), j);
    for(int j = 0; j < 3; ++j)
      Jac(i, 4 + j) = -V(i) * std::pow(X(i), j + 1);
  }
}

double evaluate(const Array<double, 1>& C, double X)
{
  double n = C(0) + X * (C(1) + X * (C(2) + X * C(3)));
  double d = 1 + X * (C(4) + X * (C(5) + X * C(6)));
  return n / d;
}
} // namespace

BOOST_FIXTURE_TEST_SUITE(rational_fit, GlobalFixture)

BOOST_AUTO_TEST_CASE(ridge_least_squares)
{
  int n = 101;
  Array<double, 1> x(n), v(n);
  for(int i = 0; i < n; ++i) {
    x(i) = -1 + 2.0 * i / (n - 1);
    v(i) = (0.2 + 0.5 * x(i)) / (1 + 0.3 * x(i) - 0.1 * x(i) * x(i));
  }
  Array<double, 2> jac;
  fit_matrix(x, v, jac);
  // Lambda 0 is the ordinary least squares fit
  Array<double, 1> c0 = RationalFit::ridge_least_squares(jac, v, 3, 0);
  Array<double, 1> cls = linear_least_squares(jac, v);
  BOOST_CHECK_MATRIX_CLOSE_TOL(c0, cls, 1e-12);
  for(int i = 0; i < n; ++i)
    BOOST_CHECK_SMALL(evaluate(c0, x(i)) - v(i), 1e-10);
  // A small lambda costs little; a large one drives the denominator to 1
  Array<double, 1> c1 = RationalFit::ridge_least_squares(jac, v, 3, 1e-6);
  for(int i = 0; i < n; ++i)
    BOOST_CHECK_SMALL(evaluate(c1, x(i)) - v(i), 1e-4);
  Array<double, 1> c2 = RationalFit::ridge_least_squares(jac, v, 3, 1e3);
  for(int j = 4; j < 7; ++j)
    BOOST_CHECK_SMALL(c2(j), 1e-5);
  BOOST_CHECK_THROW(RationalFit::ridge_least_squares(jac, v, 8, 1e-6),
                    Exception);
}

BOOST_AUTO_TEST_CASE(lambda_start)
{
  BOOST_CHECK_CLOSE(RationalFit::lambda_start(512), 0.01 / 512, 1e-12);
  BOOST_CHECK_CLOSE(RationalFit::lambda_start(100, 0.1), 1e-3, 1e-12);
}

BOOST_AUTO_TEST_CASE(search)
{
  int n = 101;
  Array<double, 1> x(n), v(n);
  for(int i = 0; i < n; ++i) {
    x(i) = -1 + 2.0 * i / (n - 1);
    v(i) = 0.5 * x(i);
  }
  Array<double, 2> jac;
  fit_matrix(x, v, jac);
  // A pole for the first 2 lambdas; then validation errors 3, 1, 2 and 5:
  // the search stops 3 decades past the first pole free lambda and takes
  // the smallest error
  int ncall = 0;
  std::vector<double> err = {3, 1, 2, 5, 0.5};
  int nval = 0;
  RationalFit::Result r = RationalFit::fit(
      jac, v, 3, 1e-6, [&](const Array<double, 1>&) { return ++ncall <= 2; },
      [&](const Array<double, 1>&) {
        Array<double, 1> e(1);
        e(0) = err[static_cast<std::size_t>(nval++)];
        return e;
      });
  BOOST_CHECK(r.pole_free);
  BOOST_CHECK_CLOSE(r.lambda, 1e-3, 1e-8);
  BOOST_CHECK_CLOSE(r.max_abs_error(), 1, 1e-12);
  BOOST_CHECK_EQUAL(ncall, 6);
  // Without validation, the first pole free lambda
  ncall = 0;
  r = RationalFit::fit(
      jac, v, 3, 1e-6, [&](const Array<double, 1>&) { return ++ncall <= 2; },
      RationalFit::ValidationError());
  BOOST_CHECK(r.pole_free);
  BOOST_CHECK_CLOSE(r.lambda, 1e-4, 1e-8);
  BOOST_CHECK_EQUAL(ncall, 3);
  // Always a pole: the search ends at the largest lambda, not pole free
  ncall = 0;
  r = RationalFit::fit(
      jac, v, 3, 1e-6,
      [&](const Array<double, 1>&) {
        ++ncall;
        return true;
      },
      RationalFit::ValidationError());
  BOOST_CHECK(!r.pole_free);
  BOOST_CHECK_CLOSE(r.lambda, RationalFit::max_lambda, 1e-12);
  BOOST_CHECK_EQUAL(ncall, 8);
}

BOOST_AUTO_TEST_CASE(hold_out)
{
  int n = 200;
  Array<double, 1> x(n), v(n);
  for(int i = 0; i < n; ++i) {
    x(i) = -1 + 2.0 * i / (n - 1);
    v(i) = (0.2 + 0.5 * x(i)) / (1 + 0.3 * x(i) - 0.1 * x(i) * x(i));
  }
  Array<double, 2> jac;
  fit_matrix(x, v, jac);
  std::vector<int> rows_seen;
  RationalFit::Result r = RationalFit::fit_hold_out(
      jac, v, 3, 1e-6, [](const Array<double, 1>&) { return false; },
      [&](const Array<double, 1>& C, const std::vector<int>& Rows) {
        rows_seen = Rows;
        Array<double, 1> e(static_cast<int>(Rows.size()));
        for(int i = 0; i < e.rows(); ++i) {
          int k = Rows[static_cast<std::size_t>(i)];
          e(i) = evaluate(C, x(k)) - v(k);
        }
        return e;
      });
  BOOST_CHECK(r.pole_free);
  BOOST_CHECK_EQUAL(static_cast<int>(rows_seen.size()), n / 5);
  BOOST_CHECK_EQUAL(rows_seen[0], 2);
  BOOST_CHECK_EQUAL(r.error.rows(), n / 5);
  BOOST_CHECK(r.max_abs_error() < 1e-4);
  // The final fit is of all the points
  for(int i = 0; i < n; ++i)
    BOOST_CHECK_SMALL(evaluate(r.coefficient, x(i)) - v(i), 1e-4);
}

BOOST_AUTO_TEST_CASE(conditioning)
{
  // Data that is a polynomial of degree 1: the denominator's x and x^2
  // can be matched by the numerator's x^2 and x^3, so two directions are
  // flat (a near common factor of N and D). The ridge of lambda_0 for an
  // image half size of 1000 pixels removes them.
  int n = 101;
  Array<double, 1> x(n), v(n);
  for(int i = 0; i < n; ++i) {
    x(i) = -1 + 2.0 * i / (n - 1);
    v(i) = 0.5 * x(i);
  }
  Array<double, 2> jac;
  fit_matrix(x, v, jac);
  FitConditioning c0(jac, 3, 1000);
  BOOST_CHECK_EQUAL(c0.singular_value_pixel().rows(), 7);
  BOOST_CHECK_EQUAL(c0.number_flat(), 2);
  BOOST_CHECK_EQUAL(c0.number_flat_denominator(), 2);
  BOOST_CHECK(c0.smallest_pixel() < 1e-8);
  BOOST_CHECK_CLOSE(c0.tolerance_pixel(), 0.01, 1e-12);
  BOOST_CHECK_EQUAL(c0.ridge_lambda(), 0);
  FitConditioning c1(jac, 3, 1000, RationalFit::lambda_start(1000));
  BOOST_CHECK_EQUAL(c1.number_flat(), 0);
  BOOST_CHECK_EQUAL(c1.number_flat_denominator(), 0);
  BOOST_CHECK(c1.smallest_pixel() >= 0.01 * (1 - 1e-6));
  BOOST_CHECK(c1.print_to_string().contains("Number flat:"));
  BOOST_CHECK_THROW(FitConditioning(jac, 8, 1000), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
