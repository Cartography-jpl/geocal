#include "unit_test_support.h"
#include "rsm_polynomial.h"
#include "geocal_exception.h"
#include <memory>
#include <sstream>
using namespace GeoCal;
using namespace blitz;

class RsmPolynomialFixture : public GlobalFixture {
public:
  RsmPolynomialFixture()
    : r1(2, 3, 4, false, 4), r2(2, 3, 4, true, 4), r3(2, 3, 4),
      cexpect1(3, 4, 5), cexpect2(3, 4, 5), cexpect3(3, 4, 5)
  {
    x = 2;
    y = 3;
    z = 4;
    int size_expect1 = 0;
    int size_expect2 = 0;
    int size_expect3 = static_cast<int>(cexpect3.size());
    for(int i = 0; i <= 2; ++i)
      for(int j = 0; j <= 3; ++j)
        for(int k = 0; k <= 4; ++k)
          if(i + j + k <= 4)
            ++size_expect1;
    size_expect2 = size_expect1 - 1;
    vexpect1 = 0;
    // Start with leading 1.0 constant term.
    vexpect2 = 1.0;
    vexpect3 = 0;
    fexpect1.resize(size_expect1);
    fexpect2.resize(size_expect2);
    fexpect3.resize(size_expect3);
    double val1 = 0.1;
    double val2 = 0.1;
    double val3 = 0.1;
    int ind1 = 0;
    int ind2 = 0;
    int ind3 = 0;
    for(int i = 0; i <= 2; ++i)
      for(int j = 0; j <= 3; ++j)
        for(int k = 0; k <= 4; ++k) {
          fexpect3(ind3++) = val3;
          cexpect3(i, j, k) = val3;
          vexpect3 += val3 * pow(x, i) * pow(y, j) * pow(z, k);
          val3 += 0.1;
          if(i + j + k <= 4) {
            fexpect1(ind1++) = val1;
            cexpect1(i, j, k) = val1;
            vexpect1 += val1 * pow(x, i) * pow(y, j) * pow(z, k);
            val1 += 0.1;
            if(i == 0 && j == 0 && k == 0) {
              cexpect2(i, j, k) = 1;
            } else {
              fexpect2(ind2++) = val2;
              cexpect2(i, j, k) = val2;
              vexpect2 += val2 * pow(x, i) * pow(y, j) * pow(z, k);
              val2 += 0.1;
            }
          } else {
            cexpect1(i, j, k) = 0;
            cexpect2(i, j, k) = 0;
          }
        }
  }
  RsmPolynomial r1, r2, r3;
  double vexpect1, vexpect2, vexpect3;
  double x, y, z;
  Array<double, 3> cexpect1, cexpect2, cexpect3;
  Array<double, 1> fexpect1, fexpect2, fexpect3;
};

BOOST_FIXTURE_TEST_SUITE(rsm_polynomial, RsmPolynomialFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  r1.fitted_coefficent(fexpect1);
  BOOST_CHECK_MATRIX_CLOSE(r1.fitted_coefficent(), fexpect1);
  BOOST_CHECK_MATRIX_CLOSE(r1.coefficient(), cexpect1);
  BOOST_CHECK_CLOSE(r1(x, y, z), vexpect1, 1e-6);
  r2.fitted_coefficent(fexpect2);
  BOOST_CHECK_MATRIX_CLOSE(r2.fitted_coefficent(), fexpect2);
  BOOST_CHECK_MATRIX_CLOSE(r2.coefficient(), cexpect2);
  BOOST_CHECK_CLOSE(r2(x, y, z), vexpect2, 1e-6);
  r3.fitted_coefficent(fexpect3);
  BOOST_CHECK_MATRIX_CLOSE(r3.fitted_coefficent(), fexpect3);
  BOOST_CHECK_MATRIX_CLOSE(r3.coefficient(), cexpect3);
  BOOST_CHECK_CLOSE(r3(x, y, z), vexpect3, 1e-6);
  blitz::Array<double, 1> xvec(3), yvec(3), zvec(3);
  blitz::Array<double, 1> r1vecexp(3), r2vecexp(3), r3vecexp(3);
  xvec = x, 10, 20;
  yvec = y, 30, 40;
  zvec = z, 15, 18;
  r1vecexp = vexpect1, r1(10, 30, 15), r1(20, 40, 18);
  r2vecexp = vexpect2, r2(10, 30, 15), r2(20, 40, 18);
  r3vecexp = vexpect3, r3(10, 30, 15), r3(20, 40, 18);
  BOOST_CHECK_MATRIX_CLOSE(r1(xvec, yvec, zvec), r1vecexp);
  BOOST_CHECK_MATRIX_CLOSE(r2(xvec, yvec, zvec), r2vecexp);
  BOOST_CHECK_MATRIX_CLOSE(r3(xvec, yvec, zvec), r3vecexp);
  // Check that we can call jacobian_fitted_coefficent. We can't
  // easily check that this
  // is right, but we verify that at a higher level when we fit for
  // RsmRationalPolynomial in that unit test.
  blitz::Array<double, 2> jac1(r1.jacobian_fitted_coefficent(xvec, yvec, zvec));
  blitz::Array<double, 2> jac2(r2.jacobian_fitted_coefficent(xvec, yvec, zvec));
  blitz::Array<double, 2> jac3(r3.jacobian_fitted_coefficent(xvec, yvec, zvec));
  BOOST_CHECK_EQUAL(jac1.rows(), xvec.rows());
  BOOST_CHECK_EQUAL(jac2.rows(), xvec.rows());
  BOOST_CHECK_EQUAL(jac3.rows(), xvec.rows());
  BOOST_CHECK_EQUAL(jac1.cols(), fexpect1.rows());
  BOOST_CHECK_EQUAL(jac2.cols(), fexpect2.rows());
  BOOST_CHECK_EQUAL(jac3.cols(), fexpect3.rows());
}

BOOST_AUTO_TEST_CASE(tre)
{
  r1.fitted_coefficent(fexpect1);
  std::stringstream in(r1.tre_string());
  BOOST_CHECK_EQUAL(
      r1.tre_string(),
      "234060+1.00000000000000E-01+1.50000000000000E+00+2.50000000000000E+00+6."
      "00000000000000E-01+1.90000000000000E+00+2.80000000000000E+00+1."
      "00000000000000E+00+2.20000000000000E+00+3.00000000000000E+00+1."
      "30000000000000E+00+2.40000000000000E+00+0.00000000000000E+00+2."
      "00000000000000E-01+1.60000000000000E+00+2.60000000000000E+00+7."
      "00000000000000E-01+2.00000000000000E+00+2.90000000000000E+00+1."
      "10000000000000E+00+2.30000000000000E+00+0.00000000000000E+00+1."
      "40000000000000E+00+0.00000000000000E+00+0.00000000000000E+00+3."
      "00000000000000E-01+1.70000000000000E+00+2.70000000000000E+00+8."
      "00000000000000E-01+2.10000000000000E+00+0.00000000000000E+00+1."
      "20000000000000E+00+0.00000000000000E+00+0.00000000000000E+00+0."
      "00000000000000E+00+0.00000000000000E+00+0.00000000000000E+00+4."
      "00000000000000E-01+1.80000000000000E+00+0.00000000000000E+00+9."
      "00000000000000E-01+0.00000000000000E+00+0.00000000000000E+00+0."
      "00000000000000E+00+0.00000000000000E+00+0.00000000000000E+00+0."
      "00000000000000E+00+0.00000000000000E+00+0.00000000000000E+00+5."
      "00000000000000E-01+0.00000000000000E+00+0.00000000000000E+00+0."
      "00000000000000E+00+0.00000000000000E+00+0.00000000000000E+00+0."
      "00000000000000E+00+0.00000000000000E+00+0.00000000000000E+00+0."
      "00000000000000E+00+0.00000000000000E+00+0.00000000000000E+00");
  RsmPolynomial r1r(1, 1, 1);
  r1r.read_tre_string(in);
  BOOST_CHECK_EQUAL(r1r.is_denominator(), false);
  BOOST_CHECK_EQUAL(r1r.max_order(), -1);
  BOOST_CHECK_MATRIX_CLOSE(r1r.coefficient(), cexpect1);
}

BOOST_AUTO_TEST_CASE(array_evaluation)
{
  // The array versions agree with the scalar one, and with a hand
  // evaluation of the polynomial.
  r1.fitted_coefficent(fexpect1);
  blitz::Array<double, 1> x1(3), y1(3), z1(3);
  x1 = 0.5, -0.25, 1.0;
  y1 = -0.3, 0.8, 0.1;
  z1 = 0.9, 0.2, -0.7;
  blitz::Array<double, 1> v1 = r1(x1, y1, z1);
  blitz::Array<double, 2> x2(2, 3), y2(2, 3), z2(2, 3);
  blitz::Array<double, 3> x3(2, 3, 2), y3(2, 3, 2), z3(2, 3, 2);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j) {
      x2(i, j) = x1(j) + 0.1 * i;
      y2(i, j) = y1(j);
      z2(i, j) = z1(j) - 0.2 * i;
      for(int k = 0; k < 2; ++k) {
        x3(i, j, k) = x1(j);
        y3(i, j, k) = y1(j) + 0.1 * k;
        z3(i, j, k) = z1(j) + 0.3 * i;
      }
    }
  blitz::Array<double, 2> v2 = r1(x2, y2, z2);
  blitz::Array<double, 3> v3 = r1(x3, y3, z3);
  for(int j = 0; j < 3; ++j) {
    // Hand evaluation from the coefficients
    double h = 0;
    for(int i = 0; i < 3; ++i)
      for(int jj = 0; jj < 4; ++jj)
        for(int k = 0; k < 5; ++k)
          h += cexpect1(i, jj, k) * pow(x1(j), i) * pow(y1(j), jj) *
               pow(z1(j), k);
    BOOST_CHECK_CLOSE(v1(j), h, 1e-8);
    BOOST_CHECK_CLOSE(v1(j), r1(x1(j), y1(j), z1(j)), 1e-8);
    for(int i = 0; i < 2; ++i) {
      BOOST_CHECK_CLOSE(v2(i, j), r1(x2(i, j), y2(i, j), z2(i, j)), 1e-8);
      for(int k = 0; k < 2; ++k)
        BOOST_CHECK_CLOSE(v3(i, j, k),
                          r1(x3(i, j, k), y3(i, j, k), z3(i, j, k)), 1e-8);
    }
  }
  blitz::Array<double, 1> bad1(2);
  bad1 = 0;
  BOOST_CHECK_THROW(r1(x1, y1, bad1), Exception);
  blitz::Array<double, 2> bad2(2, 2);
  bad2 = 0;
  BOOST_CHECK_THROW(r1(x2, y2, bad2), Exception);
  BOOST_CHECK_THROW(r1.jacobian_fitted_coefficent(x1, y1, bad1), Exception);
  blitz::Array<double, 3> bad3(2, 3, 3);
  bad3 = 0;
  BOOST_CHECK_THROW(r1(x3, y3, bad3), Exception);
}

BOOST_AUTO_TEST_CASE(jacobians)
{
  r2.fitted_coefficent(fexpect2);
  double x0 = 0.4, y0 = -0.6, z0 = 0.3;
  blitz::Array<double, 1> j = r2.jacobian(x0, y0, z0);
  double e = 1e-6;
  BOOST_CHECK_CLOSE(j(0), (r2(x0 + e, y0, z0) - r2(x0 - e, y0, z0)) / (2 * e),
                    1e-4);
  BOOST_CHECK_CLOSE(j(1), (r2(x0, y0 + e, z0) - r2(x0, y0 - e, z0)) / (2 * e),
                    1e-4);
  BOOST_CHECK_CLOSE(j(2), (r2(x0, y0, z0 + e) - r2(x0, y0, z0 - e)) / (2 * e),
                    1e-4);
  // The jacobian wrt fitted coefficients, times the coefficients, gives the
  // value for polynomial (less the fixed leading 1 for a denominator)
  blitz::Array<double, 1> xv(1), yv(1), zv(1);
  xv = x0;
  yv = y0;
  zv = z0;
  blitz::Array<double, 2> jf = r2.jacobian_fitted_coefficent(xv, yv, zv);
  double sum = 1.0;
  for(int i = 0; i < jf.cols(); ++i)
    sum += jf(0, i) * fexpect2(i);
  BOOST_CHECK_CLOSE(sum, r2(x0, y0, z0), 1e-8);
}

BOOST_AUTO_TEST_CASE(zero_crossing)
{
  // 1 + 2x crosses zero at x=-0.5, 3 + x doesn't over [-1,1]
  RsmPolynomial crossing(1, 0, 0, true);
  blitz::Array<double, 1> f(1);
  f = 2.0;
  crossing.fitted_coefficent(f);
  BOOST_CHECK_CLOSE(crossing(-0.5, 0, 0), 0.0, 1e-8);
  BOOST_CHECK(crossing.check_zero_crossing());
  RsmPolynomial ok(1, 0, 0, true);
  f = 0.5;
  ok.fitted_coefficent(f);
  BOOST_CHECK(!ok.check_zero_crossing());
  // Sum of coefficients is > 1 so the quick sufficient test can't decide,
  // but the polynomial 1 + 0.45 y + 0.5 x + 0.2 xy is positive over the cube
  RsmPolynomial ok2(1, 1, 0, true);
  blitz::Array<double, 1> f3(3);
  f3 = 0.45, 0.5, 0.2;
  ok2.fitted_coefficent(f3);
  BOOST_CHECK(ok2(-1, -1, 0) > 0);
  BOOST_CHECK(!ok2.check_zero_crossing());
  // Same but with a bigger y term, so it does cross
  f3 = 0.8, 0.5, 0.2;
  ok2.fitted_coefficent(f3);
  BOOST_CHECK(ok2.check_zero_crossing());
  // Wrong size of fitted coefficents
  blitz::Array<double, 1> bad(3);
  bad = 0;
  BOOST_CHECK_THROW(ok.fitted_coefficent(bad), Exception);
  // Finding 162: the answer doesn't depend on the constant term being 1.
  // 0.5 + 0.8x crosses at -0.625, as does 1.5 + 2.4x.
  RsmPolynomial p(1, 0, 0, false);
  blitz::Array<double, 1> f2(2);
  for(double scale : {1.0, 3.0, -2.0}) {
    f2 = 0.5 * scale, 0.8 * scale;
    p.fitted_coefficent(f2);
    BOOST_CHECK(p.check_zero_crossing());
  }
  // 0.5 + 0.4x doesn't
  f2 = 0.5, 0.4;
  p.fitted_coefficent(f2);
  BOOST_CHECK(!p.check_zero_crossing());
  double vmin, vmax;
  p.min_max_on_grid(0.1, vmin, vmax);
  BOOST_CHECK_CLOSE(vmin, 0.1, 1e-8);
  BOOST_CHECK_CLOSE(vmax, 0.9, 1e-8);
  BOOST_CHECK_THROW(p.min_max_on_grid(0, vmin, vmax), Exception);
}

BOOST_AUTO_TEST_CASE(rpc_coefficients_and_print)
{
  std::array<double, 20> v{};
  for(int i = 0; i < 20; ++i)
    v[static_cast<std::size_t>(i)] = 0.1 * (i + 1);
  RsmPolynomial p(3, 3, 3);
  p.set_rpc_coeff(v);
  // RPC B ordering: 1 x y z xy xz yz xx yy zz ...
  double local_x = 0.3, local_y = -0.2, local_z = 0.5;
  double expect = v[0] + v[1] * local_x + v[2] * local_y + v[3] * local_z +
                  v[4] * local_x * local_y + v[5] * local_x * local_z +
                  v[6] * local_y * local_z + v[7] * local_x * local_x +
                  v[8] * local_y * local_y + v[9] * local_z * local_z +
                  v[10] * local_x * local_y * local_z +
                  v[11] * local_x * local_x * local_x +
                  v[12] * local_x * local_y * local_y +
                  v[13] * local_x * local_z * local_z +
                  v[14] * local_x * local_x * local_y +
                  v[15] * local_y * local_y * local_y +
                  v[16] * local_y * local_z * local_z +
                  v[17] * local_x * local_x * local_z +
                  v[18] * local_y * local_y * local_z +
                  v[19] * local_z * local_z * local_z;
  BOOST_CHECK_CLOSE(p(local_x, local_y, local_z), expect, 1e-10);
  RsmPolynomial small(2, 3, 3);
  BOOST_CHECK_THROW(small.set_rpc_coeff(v), Exception);
  std::ostringstream os;
  p.print(os);
  BOOST_CHECK(os.str().contains("Np x:           3"));
}

BOOST_AUTO_TEST_CASE(tre_failures)
{
  r1.fitted_coefficent(fexpect1);
  // The TRE only supports order up to 5
  RsmPolynomial big(6, 1, 1);
  BOOST_CHECK_THROW(big.tre_string(), Exception);
  std::string t = r1.tre_string();
  std::stringstream in(t.substr(0, t.size() - 10));
  RsmPolynomial r1r(1, 1, 1);
  BOOST_CHECK_THROW(r1r.read_tre_string(in), Exception);
  // Values round trip to the TRE precision for the denominator too
  r2.fitted_coefficent(fexpect2);
  std::stringstream in2(r2.tre_string());
  RsmPolynomial r2r(1, 1, 1);
  r2r.read_tre_string(in2);
  BOOST_CHECK_MATRIX_CLOSE(r2r.coefficient(), cexpect2);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  r1.fitted_coefficent(fexpect1);
  std::shared_ptr<RsmPolynomial> r = std::make_shared<RsmPolynomial>(r1);
  std::string d = serialize_write_string(r);
  if(false)
    std::cerr << d;
  std::shared_ptr<RsmPolynomial> rr = serialize_read_string<RsmPolynomial>(d);
  BOOST_CHECK_MATRIX_CLOSE(r1.coefficient(), rr->coefficient());
  BOOST_CHECK_EQUAL(r1.is_denominator(), rr->is_denominator());
  BOOST_CHECK_EQUAL(r1.max_order(), rr->max_order());
}
BOOST_AUTO_TEST_SUITE_END()
