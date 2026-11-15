#include "unit_test_support.h"
#include "geocal_linear_algebra.h"
#include "geocal_exception.h"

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

BOOST_AUTO_TEST_SUITE_END()
