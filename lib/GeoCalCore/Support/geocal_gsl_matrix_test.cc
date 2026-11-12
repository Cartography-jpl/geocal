#include "unit_test_support.h"
#include "geocal_gsl_matrix.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(geocal_gsl_matrix, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  blitz::Array<double, 2> t1(2, 3);
  t1 = 1, 2, 3, 5, 5, 6;
  GslMatrix m1(t1);
  BOOST_CHECK(blitz::all(fabs(m1.blitz_array() - t1) < 1e-8));
  BOOST_CHECK_EQUAL(m1.gsl()->size1, static_cast<size_t>(2));
  BOOST_CHECK_EQUAL(m1.gsl()->size2, static_cast<size_t>(3));
  for(int i = 0; i < t1.extent(0); ++i)
    for(int j = 0; j < t1.extent(1); ++j)
      BOOST_CHECK_CLOSE(gsl_matrix_get(m1.gsl(), static_cast<std::size_t>(i),
                                       static_cast<std::size_t>(j)),
                        t1(i, j), 1e-4);
  gsl_matrix_set(m1.gsl(), 1, 2, 3.0);
  BOOST_CHECK_CLOSE(t1(1, 2), 3.0, 1e-4);
  gsl_matrix* t2 = gsl_matrix_alloc(2, 3);
  GslMatrix m2(t2);
  m2.blitz_array() = t1;
  BOOST_CHECK(blitz::all(fabs(m2.blitz_array() - t1) < 1e-8));
  BOOST_CHECK_EQUAL(m2.gsl()->size1, static_cast<size_t>(2));
  BOOST_CHECK_EQUAL(m2.gsl()->size2, static_cast<size_t>(3));
  for(int i = 0; i < t1.extent(0); ++i)
    for(int j = 0; j < t1.extent(1); ++j)
      BOOST_CHECK_CLOSE(gsl_matrix_get(m2.gsl(), static_cast<std::size_t>(i),
                                       static_cast<std::size_t>(j)),
                        t1(i, j), 1e-4);
}

BOOST_AUTO_TEST_CASE(geocal_gsl_vector)
{
  blitz::Array<double, 1> t1(3);
  t1 = 1, 2, 3;
  GslVector m1(t1);
  BOOST_CHECK(blitz::all(fabs(m1.blitz_array() - t1) < 1e-8));
  BOOST_CHECK_EQUAL(m1.gsl()->size, static_cast<size_t>(3));
  for(int i = 0; i < t1.extent(0); ++i)
    BOOST_CHECK_CLOSE(gsl_vector_get(m1.gsl(), static_cast<std::size_t>(i)),
                      t1(i), 1e-4);
  gsl_vector_set(m1.gsl(), 1, 3.0);
  BOOST_CHECK_CLOSE(t1(1), 3.0, 1e-4);
  gsl_vector* t2 = gsl_vector_alloc(3);
  GslVector m2(t2);
  m2.blitz_array() = t1;
  BOOST_CHECK(blitz::all(fabs(m2.blitz_array() - t1) < 1e-8));
  BOOST_CHECK_EQUAL(m2.gsl()->size, static_cast<size_t>(3));
  for(int i = 0; i < t1.extent(0); ++i)
    BOOST_CHECK_CLOSE(gsl_vector_get(m2.gsl(), static_cast<std::size_t>(i)),
                      t1(i), 1e-4);
}

BOOST_AUTO_TEST_CASE(matrix_noncontiguous_and_const)
{
  blitz::Array<double, 2> t1(3, 4);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 4; ++j)
      t1(i, j) = 10 * i + j;
  // Non contiguous view (every other column) must be copied
  blitz::Array<double, 2> v = t1(blitz::Range::all(), blitz::Range(0, 2, 2));
  BOOST_CHECK(!v.isStorageContiguous());
  GslMatrix m(v);
  BOOST_CHECK_EQUAL(m.gsl()->size1, static_cast<size_t>(3));
  BOOST_CHECK_EQUAL(m.gsl()->size2, static_cast<size_t>(2));
  BOOST_CHECK_CLOSE(gsl_matrix_get(m.gsl(), 2, 1), 22.0, 1e-8);
  gsl_matrix_set(m.gsl(), 2, 1, -5.0);
  BOOST_CHECK_CLOSE(t1(2, 2), 22.0, 1e-8); // original not changed
  // A const array also gets copied, original is unchanged
  const blitz::Array<double, 2>& ct1 = t1;
  GslMatrix mc(ct1);
  gsl_matrix_set(mc.gsl(), 0, 0, 99.0);
  BOOST_CHECK_CLOSE(t1(0, 0), 0.0, 1e-8);
  BOOST_CHECK_CLOSE(mc.blitz_array()(0, 0), 99.0, 1e-8);
  // Resetting an object releases the old data and uses the new
  GslMatrix mr;
  BOOST_CHECK(mr.gsl() == nullptr);
  mr.reset(t1);
  BOOST_CHECK_EQUAL(mr.gsl()->size2, static_cast<size_t>(4));
  gsl_matrix* g = gsl_matrix_alloc(2, 2);
  gsl_matrix_set_all(g, 7.0);
  mr.reset(g);
  BOOST_CHECK_EQUAL(mr.gsl()->size1, static_cast<size_t>(2));
  BOOST_CHECK_CLOSE(mr.blitz_array()(1, 1), 7.0, 1e-8);
  blitz::Array<double, 2> t3(2, 5);
  t3 = 1.5;
  mr.reset(t3);
  BOOST_CHECK_EQUAL(mr.gsl()->size2, static_cast<size_t>(5));
  BOOST_CHECK_CLOSE(gsl_matrix_get(mr.gsl(), 1, 4), 1.5, 1e-8);
}

BOOST_AUTO_TEST_CASE(matrix_not_owned_and_submatrix)
{
  // Not owned: wrapper must not free the matrix when it goes away
  gsl_matrix* g = gsl_matrix_alloc(4, 5);
  for(int i = 0; i < 4; ++i)
    for(int j = 0; j < 5; ++j)
      gsl_matrix_set(g, static_cast<std::size_t>(i),
                     static_cast<std::size_t>(j), 10 * i + j);
  {
    GslMatrix m(g, false);
    BOOST_CHECK_CLOSE(m.blitz_array()(3, 4), 34.0, 1e-8);
  }
  BOOST_CHECK_CLOSE(gsl_matrix_get(g, 3, 4), 34.0, 1e-8);
  // View of a submatrix has tda != size2, which the blitz array must
  // account for.
  gsl_matrix_view sv = gsl_matrix_submatrix(g, 1, 2, 2, 3);
  GslMatrix sm(&sv.matrix, false);
  BOOST_CHECK_EQUAL(sm.blitz_array().extent(0), 2);
  BOOST_CHECK_EQUAL(sm.blitz_array().extent(1), 3);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      BOOST_CHECK_CLOSE(sm.blitz_array()(i, j), 10 * (i + 1) + j + 2, 1e-8);
  gsl_matrix_free(g);
}

BOOST_AUTO_TEST_CASE(vector_noncontiguous_and_reset)
{
  blitz::Array<double, 1> t1(6);
  t1 = 0, 1, 2, 3, 4, 5;
  blitz::Array<double, 1> v = t1(blitz::Range(0, 4, 2));
  BOOST_CHECK(!v.isStorageContiguous());
  GslVector gv(v);
  BOOST_CHECK_EQUAL(gv.gsl()->size, static_cast<size_t>(3));
  BOOST_CHECK_CLOSE(gsl_vector_get(gv.gsl(), 2), 4.0, 1e-8);
  gsl_vector_set(gv.gsl(), 2, -1.0);
  BOOST_CHECK_CLOSE(t1(4), 4.0, 1e-8); // original not changed
  const blitz::Array<double, 1>& ct1 = t1;
  GslVector gc(ct1);
  gsl_vector_set(gc.gsl(), 0, 9.0);
  BOOST_CHECK_CLOSE(t1(0), 0.0, 1e-8);
  GslVector gr;
  BOOST_CHECK(gr.gsl() == nullptr);
  gr.reset(t1);
  BOOST_CHECK_EQUAL(gr.gsl()->size, static_cast<size_t>(6));
  gsl_vector* g = gsl_vector_alloc(2);
  gsl_vector_set_all(g, 3.0);
  gr.reset(g);
  BOOST_CHECK_EQUAL(gr.gsl()->size, static_cast<size_t>(2));
  blitz::Array<double, 1> t3(4);
  t3 = 2.5;
  gr.reset(t3);
  BOOST_CHECK_EQUAL(gr.gsl()->size, static_cast<size_t>(4));
  // Not owned, with a strided view of a gsl vector
  gsl_vector* g2 = gsl_vector_alloc(6);
  for(int i = 0; i < 6; ++i)
    gsl_vector_set(g2, static_cast<std::size_t>(i), i);
  {
    gsl_vector_view sv = gsl_vector_subvector_with_stride(g2, 1, 2, 3);
    GslVector gs(&sv.vector, false);
    BOOST_CHECK_EQUAL(gs.blitz_array().extent(0), 3);
    BOOST_CHECK_CLOSE(gs.blitz_array()(0), 1.0, 1e-8);
    BOOST_CHECK_CLOSE(gs.blitz_array()(1), 3.0, 1e-8);
    BOOST_CHECK_CLOSE(gs.blitz_array()(2), 5.0, 1e-8);
  }
  BOOST_CHECK_CLOSE(gsl_vector_get(g2, 5), 5.0, 1e-8);
  gsl_vector_free(g2);
}

BOOST_AUTO_TEST_SUITE_END()
