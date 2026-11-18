#include "unit_test_support.h"
#include "rsm_low_order_polynomial.h"
#include "rsm_fixture.h"
#include <array>
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(rsm_low_order_polynomial, RsmLowOrderPolynomialFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = rlop->image_coordinate(gp.longitude(), gp.latitude(),
                                              gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 3e-2);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 3e-2);
}

BOOST_AUTO_TEST_CASE(tre)
{
  std::stringstream in(rlop->tre_string());
  // Don't actually check this, minor differences on machines might
  // have the exact polynomial coefficients vary
  // BOOST_CHECK_EQUAL(rlop->tre_string(), "Blah");
  RsmLowOrderPolynomial r;
  r.read_tre_string(in);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = r.image_coordinate(gp.longitude(), gp.latitude(),
                                          gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 3e-2);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 3e-2);
}

BOOST_AUTO_TEST_CASE(fit_data_recovers_coefficients)
{
  // Data made from known quadratic coefficients should give those back
  std::array<double, 10> cl = {10,   2,    -3,  0.5,   0.1,
                               -0.2, 0.05, 0.3, -0.04, 0.02};
  std::array<double, 10> cs = {-5,   1,    4,   -0.7, -0.3,
                               0.15, 0.02, 0.1, 0.06, -0.01};
  std::vector<double> ln, smp, x, y, z;
  for(int i = 0; i < 6; ++i)
    for(int j = 0; j < 6; ++j)
      for(int k = 0; k < 4; ++k) {
        double X = -1 + 0.4 * i, Y = -1 + 0.4 * j, Z = -1 + 0.6 * k;
        x.push_back(X);
        y.push_back(Y);
        z.push_back(Z);
        ln.push_back(cl[0] + cl[1] * X + cl[2] * Y + cl[3] * Z + cl[4] * X * X +
                     cl[5] * X * Y + cl[6] * X * Z + cl[7] * Y * Y +
                     cl[8] * Y * Z + cl[9] * Z * Z);
        smp.push_back(cs[0] + cs[1] * X + cs[2] * Y + cs[3] * Z +
                      cs[4] * X * X + cs[5] * X * Y + cs[6] * X * Z +
                      cs[7] * Y * Y + cs[8] * Y * Z + cs[9] * Z * Z);
      }
  RsmLowOrderPolynomial r;
  r.fit_data(ln, smp, x, y, z);
  Array<double, 1> pl = r.parameter_line();
  Array<double, 1> ps = r.parameter_sample();
  for(int i = 0; i < 10; ++i) {
    BOOST_CHECK_SMALL(pl(i) - cl[static_cast<std::size_t>(i)], 1e-8);
    BOOST_CHECK_SMALL(ps(i) - cs[static_cast<std::size_t>(i)], 1e-8);
  }
  // Mismatched sizes
  std::vector<double> bad(3, 0.0);
  BOOST_CHECK_THROW(r.fit_data(ln, smp, x, y, bad), Exception);
  BOOST_CHECK_THROW(r.fit_data(ln, smp, x, bad, z), Exception);
  BOOST_CHECK_THROW(r.fit_data(ln, smp, bad, y, z), Exception);
  BOOST_CHECK_THROW(r.fit_data(ln, bad, x, y, z), Exception);
  BOOST_CHECK_THROW(r.fit_data(bad, smp, x, y, z), Exception);
  // Array versions of image_coordinate match the scalar one
  Array<double, 1> x1(3), y1(3), z1(3);
  x1 = 0.1, -0.5, 0.9;
  y1 = 0.3, 0.2, -0.8;
  z1 = -0.4, 0.7, 0.0;
  Array<double, 2> a1 = r.image_coordinate(x1, y1, z1);
  Array<double, 2> x2(2, 3), y2(2, 3), z2(2, 3);
  Array<double, 3> x3(2, 3, 2), y3(2, 3, 2), z3(2, 3, 2);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j) {
      x2(i, j) = x1(j) + 0.1 * i;
      y2(i, j) = y1(j);
      z2(i, j) = z1(j) - 0.1 * i;
      for(int k = 0; k < 2; ++k) {
        x3(i, j, k) = x1(j);
        y3(i, j, k) = y1(j) + 0.1 * k;
        z3(i, j, k) = z1(j) + 0.1 * i;
      }
    }
  Array<double, 3> a2 = r.image_coordinate(x2, y2, z2);
  Array<double, 4> a3 = r.image_coordinate(x3, y3, z3);
  for(int j = 0; j < 3; ++j) {
    ImageCoordinate ic = r.image_coordinate(x1(j), y1(j), z1(j));
    BOOST_CHECK_SMALL(a1(0, j) - ic.line, 1e-9);
    BOOST_CHECK_SMALL(a1(1, j) - ic.sample, 1e-9);
    for(int i = 0; i < 2; ++i) {
      ImageCoordinate ic2 = r.image_coordinate(x2(i, j), y2(i, j), z2(i, j));
      BOOST_CHECK_SMALL(a2(0, i, j) - ic2.line, 1e-9);
      BOOST_CHECK_SMALL(a2(1, i, j) - ic2.sample, 1e-9);
      for(int k = 0; k < 2; ++k) {
        ImageCoordinate ic3 =
            r.image_coordinate(x3(i, j, k), y3(i, j, k), z3(i, j, k));
        BOOST_CHECK_SMALL(a3(0, i, j, k) - ic3.line, 1e-9);
        BOOST_CHECK_SMALL(a3(1, i, j, k) - ic3.sample, 1e-9);
      }
    }
  }
  Array<double, 1> badz(2);
  badz = 0;
  BOOST_CHECK_THROW(r.image_coordinate(x1, y1, badz), Exception);
  Array<double, 2> bad2(2, 2), bad2b(3, 3);
  bad2 = 0;
  bad2b = 0;
  BOOST_CHECK_THROW(r.image_coordinate(x2, y2, bad2), Exception);
  BOOST_CHECK_THROW(r.image_coordinate(x2, bad2b, z2), Exception);
  Array<double, 3> bad3(2, 3, 3);
  bad3 = 0;
  BOOST_CHECK_THROW(r.image_coordinate(x3, y3, bad3), Exception);
}

BOOST_AUTO_TEST_CASE(accessors_and_tre_values)
{
  RsmLowOrderPolynomial r(5, 6, 7, true);
  BOOST_CHECK_EQUAL(r.number_line_fit(), 5);
  BOOST_CHECK_EQUAL(r.number_sample_fit(), 6);
  BOOST_CHECK_EQUAL(r.number_height_fit(), 7);
  BOOST_CHECK(r.ignore_igc_error_in_fit());
  r.number_line_fit(8);
  r.number_sample_fit(9);
  r.number_height_fit(10);
  r.ignore_igc_error_in_fit(false);
  BOOST_CHECK_EQUAL(r.number_line_fit(), 8);
  BOOST_CHECK_EQUAL(r.number_sample_fit(), 9);
  BOOST_CHECK_EQUAL(r.number_height_fit(), 10);
  BOOST_CHECK(!r.ignore_igc_error_in_fit());
  r.min_line(1);
  r.max_line(2);
  r.min_sample(3);
  r.max_sample(4);
  BOOST_CHECK_EQUAL(r.min_line(), 1);
  BOOST_CHECK_EQUAL(r.max_line(), 2);
  BOOST_CHECK_EQUAL(r.min_sample(), 3);
  BOOST_CHECK_EQUAL(r.max_sample(), 4);
  std::ostringstream os;
  os << r;
  BOOST_CHECK(os.str().contains("RsmLowOrderPolynomial"));
  // TRE round trip keeps the coefficients (to the TRE's 15 digits)
  std::string t = rlop->tre_string();
  BOOST_CHECK_EQUAL(static_cast<int>(t.size()), 20 * 21);
  std::stringstream in(t);
  RsmLowOrderPolynomial r2;
  r2.read_tre_string(in);
  for(int i = 0; i < 10; ++i) {
    BOOST_CHECK_SMALL(r2.parameter_line()(i) - rlop->parameter_line()(i),
                      1e-12 * (1 + fabs(rlop->parameter_line()(i))));
    BOOST_CHECK_SMALL(r2.parameter_sample()(i) - rlop->parameter_sample()(i),
                      1e-12 * (1 + fabs(rlop->parameter_sample()(i))));
  }
  // Too short a TRE
  std::stringstream in2(t.substr(0, t.size() - 10));
  BOOST_CHECK_THROW(r2.read_tre_string(in2), Exception);
}

BOOST_AUTO_TEST_CASE(fit_with_no_points)
{
  // Imaging heights that the Igc can't handle gives nothing to fit.
  RsmLowOrderPolynomial r(3, 3, 3, false);
  BOOST_CHECK_THROW(r.fit(*igc, *cconv, 1e10, 2e10, 0, 100, 0, 100),
                    std::exception);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  std::string d = serialize_write_string(rlop);
  if(false)
    std::cerr << d;
  std::shared_ptr<RsmLowOrderPolynomial> rr =
      serialize_read_string<RsmLowOrderPolynomial>(d);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = rr->image_coordinate(gp.longitude(), gp.latitude(),
                                            gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 3e-2);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 3e-2);
}
BOOST_AUTO_TEST_SUITE_END()
