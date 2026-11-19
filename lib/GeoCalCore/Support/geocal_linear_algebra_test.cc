#include "unit_test_support.h"
#include "geocal_linear_algebra.h"
#include "geocal_exception.h"
#include <limits>

using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(geocal_linear_algebra, GlobalFixture)

BOOST_AUTO_TEST_CASE(invert_matrix)
{
  Array<double, 2> a(3, 3);
  a = 4, 7, 2, 3, 6, 1, 2, 5, 3;
  Array<double, 2> ainv = invert(a);
  firstIndex i1;
  secondIndex i2;
  thirdIndex i3;
  Array<double, 2> prod(3, 3);
  prod = sum(a(i1, i3) * ainv(i3, i2), i3);
  Array<double, 2> ident(3, 3);
  ident = 1, 0, 0, 0, 1, 0, 0, 0, 1;
  BOOST_CHECK_MATRIX_CLOSE_TOL(prod, ident, 1e-12);
  // A strided view with a nonzero base works too, and the input is
  // unchanged.
  Array<double, 2> big(Range(5, 10), Range(5, 10));
  big = 0;
  Array<double, 2> view = big(Range(5, 9, 2), Range(5, 9, 2));
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 3; ++j)
      view(view.lbound(0) + i, view.lbound(1) + j) = a(i, j);
  BOOST_CHECK_MATRIX_CLOSE_TOL(invert(view), ainv, 1e-12);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 3; ++j)
      BOOST_CHECK_EQUAL(view(view.lbound(0) + i, view.lbound(1) + j), a(i, j));
}

BOOST_AUTO_TEST_CASE(invert_errors)
{
  Array<double, 2> notsquare(2, 3);
  notsquare = 1;
  BOOST_CHECK_THROW(invert(notsquare), Exception);
  Array<double, 2> singular(2, 2);
  singular = 1, 2, 2, 4;
  BOOST_CHECK_THROW(invert(singular), Exception);
}

BOOST_AUTO_TEST_CASE(least_squares)
{
  // y = 2 + 3 x - x^2 exactly: the fit recovers it, with chi^2 zero.
  int n = 10;
  Array<double, 2> x(n, 3);
  Array<double, 1> y(n), w(n);
  for(int i = 0; i < n; ++i) {
    double v = 0.5 * i;
    x(i, 0) = 1;
    x(i, 1) = v;
    x(i, 2) = v * v;
    y(i) = 2 + 3 * v - v * v;
    w(i) = 1 + i;
  }
  double chisq;
  Array<double, 1> c = linear_least_squares(x, y, &chisq);
  Array<double, 1> expect(3);
  expect = 2, 3, -1;
  BOOST_CHECK_MATRIX_CLOSE_TOL(c, expect, 1e-10);
  BOOST_CHECK_SMALL(chisq, 1e-18);
  BOOST_CHECK_MATRIX_CLOSE_TOL(linear_least_squares(x, w, y), expect, 1e-10);
  // With a perturbed point: chi^2 is the (weighted) sum of squared
  // residuals at the solution.
  y(4) += 0.5;
  c.reference(linear_least_squares(x, y, &chisq));
  firstIndex i1;
  secondIndex i2;
  Array<double, 1> r(n);
  r = y - sum(x(i1, i2) * c(i2), i2);
  BOOST_CHECK_CLOSE(chisq, sum(r * r), 1e-10);
  c.reference(linear_least_squares(x, w, y, &chisq));
  r = y - sum(x(i1, i2) * c(i2), i2);
  BOOST_CHECK_CLOSE(chisq, sum(w * r * r), 1e-10);
  // The weighted fit pulls less toward a point with a small weight.
  Array<double, 1> w2(w.copy());
  w2(4) = 1e-6;
  Array<double, 1> c2 = linear_least_squares(x, w2, y);
  BOOST_CHECK(max(abs(c2 - expect)) < max(abs(c - expect)));
  // A rank deficient X (two equal columns) gives the minimum norm
  // solution.
  Array<double, 2> xd(n, 3);
  for(int i = 0; i < n; ++i) {
    xd(i, 0) = 1;
    xd(i, 1) = i;
    xd(i, 2) = i;
    y(i) = 2 + 3 * i;
  }
  Array<double, 1> expect_d(3);
  expect_d = 2, 1.5, 1.5;
  BOOST_CHECK_MATRIX_CLOSE_TOL(linear_least_squares(xd, y), expect_d, 1e-10);
}

BOOST_AUTO_TEST_CASE(least_squares_errors)
{
  Array<double, 2> x(5, 2);
  x = 1;
  Array<double, 1> y(4), w(5), y5(5);
  y = 1;
  w = 1;
  y5 = 1;
  BOOST_CHECK_THROW(linear_least_squares(x, y), Exception);
  BOOST_CHECK_THROW(linear_least_squares(x, w, y), Exception);
  Array<double, 1> w4(4);
  w4 = 1;
  BOOST_CHECK_THROW(linear_least_squares(x, w4, y5), Exception);
  w(2) = -1;
  BOOST_CHECK_THROW(linear_least_squares(x, w, y5), Exception);
}

BOOST_AUTO_TEST_CASE(least_squares_empty_and_non_finite)
{
  // An empty matrix crashed Eigen's SVD, and a NaN in the matrix gave all
  // zero coefficients (review pass 2, 3.2 and 3.3).
  Array<double, 2> x0(0, 3), x1(3, 0);
  Array<double, 1> y0(0), y3(3);
  y3 = 1;
  BOOST_CHECK_THROW(linear_least_squares(x0, y0), Exception);
  BOOST_CHECK_THROW(linear_least_squares(x1, y3), Exception);
  Array<double, 2> x(4, 2);
  x = 1, 2, 3, 4, 5, 6, 7, 9;
  Array<double, 1> y(4), w(4);
  y = 1, 2, 3, 4;
  w = 1;
  x(1, 0) = std::numeric_limits<double>::quiet_NaN();
  BOOST_CHECK_THROW(linear_least_squares(x, y), Exception);
  BOOST_CHECK_THROW(linear_least_squares(x, w, y), Exception);
  x(1, 0) = 3;
  y(2) = std::numeric_limits<double>::infinity();
  BOOST_CHECK_THROW(linear_least_squares(x, y), Exception);
  y(2) = 3;
  BOOST_CHECK_NO_THROW(linear_least_squares(x, w, y));
}

BOOST_AUTO_TEST_SUITE_END()
