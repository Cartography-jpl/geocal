#include "unit_test_support.h"
#include "nitf_support.h"

using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(nitf_support, GlobalFixture)

BOOST_AUTO_TEST_CASE(quaternion_conversion)
{
  // NITF (q1, q2, q3, q4) = (i, j, k, real) maps to the conjugate
  // convention (real, -i, -j, -k).
  Array<double, 1> nitf(4);
  nitf = 0.1, 0.2, 0.3, 0.9;
  boost::math::quaternion<double> q = nitf_to_quaternion(nitf);
  BOOST_CHECK_EQUAL(q.R_component_1(), 0.9);
  BOOST_CHECK_EQUAL(q.R_component_2(), -0.1);
  BOOST_CHECK_EQUAL(q.R_component_3(), -0.2);
  BOOST_CHECK_EQUAL(q.R_component_4(), -0.3);
  // Round trip
  Array<double, 1> back = quaternion_to_nitf(q);
  BOOST_CHECK_MATRIX_CLOSE_TOL(back, nitf, 1e-15);
  // Array of the quaternion in boost order (a, b, c, d)
  Array<double, 1> qa(4);
  qa = q.R_component_1(), q.R_component_2(), q.R_component_3(),
  q.R_component_4();
  Array<double, 1> back2 = quaternion_to_nitf(qa);
  BOOST_CHECK_MATRIX_CLOSE_TOL(back2, nitf, 1e-15);
  // 2D version converts each row
  Array<double, 2> q2(3, 4);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 4; ++j)
      q2(i, j) = 0.1 * (i + 1) * (j + 1);
  Array<double, 2> n2 = quaternion_to_nitf(q2);
  for(int i = 0; i < 3; ++i) {
    Array<double, 1> row(q2(i, Range::all()).copy());
    Array<double, 1> expect = quaternion_to_nitf(row);
    Array<double, 1> got(n2(i, Range::all()).copy());
    BOOST_CHECK_MATRIX_CLOSE_TOL(got, expect, 1e-15);
  }
  // A unit rotation by 90 degrees about z in NITF form stays unit norm
  Array<double, 1> r(4);
  r = 0, 0, sqrt(0.5), sqrt(0.5);
  BOOST_CHECK_CLOSE(norm(nitf_to_quaternion(r)), 1.0, 1e-12);
}

BOOST_AUTO_TEST_CASE(wrong_sizes)
{
  Array<double, 1> bad(3);
  bad = 1, 2, 3;
  BOOST_CHECK_THROW(nitf_to_quaternion(bad), Exception);
  BOOST_CHECK_THROW(quaternion_to_nitf(bad), Exception);
  Array<double, 2> bad2(2, 3);
  bad2 = 1;
  BOOST_CHECK_THROW(quaternion_to_nitf(bad2), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
