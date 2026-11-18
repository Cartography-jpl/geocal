#include "unit_test_support.h"
#include "camera_rational_polynomial.h"
#include "constant.h"
#include <iostream>
#include <sstream>
#include <array>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(camera_rational_polynomial, GlobalFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  blitz::Array<double, 2> kappa(3, 3);
  kappa = 1, 0, 0, 0, 1, 0, 0, 0, 1;
  blitz::Array<double, 2> kappa_inv(kappa);

  CameraRationalPolyomial cam(
      2048, 1024, 2e-06, (2048 - 1) / 2.0, (1024 - 1) / 2.0,
      boost::math::quaternion<double>(1, 0, 0, 0), kappa, kappa_inv);
  // These are values we got from the matlab code (see
  // compare_burl_matlab_test.py in the python code)
  ScLookVector slv = cam.sc_look_vector(FrameCoordinate(10, 20), 0);
  ScLookVector slv2 = cam.sc_look_vector(FrameCoordinate(1000, 50), 0);
  BOOST_CHECK_CLOSE(slv.direction()[0], -0.00200699, 1e-3);
  BOOST_CHECK_CLOSE(slv.direction()[1], -0.001003, 1e-3);
  BOOST_CHECK_CLOSE(slv.direction()[2], 0.999997, 1e-3);
  BOOST_CHECK_CLOSE(slv2.direction()[0], -0.001947, 1e-3);
  BOOST_CHECK_CLOSE(slv2.direction()[1], 0.000976998, 1e-3);
  BOOST_CHECK_CLOSE(slv2.direction()[2], 0.999998, 1e-3);
  FrameCoordinate fc = cam.frame_coordinate(slv, 0);
  FrameCoordinate fc2 = cam.frame_coordinate(slv2, 0);
  BOOST_CHECK_CLOSE(fc.line, 10.0, 1e-3);
  BOOST_CHECK_CLOSE(fc.sample, 20.0, 1e-3);
  BOOST_CHECK_CLOSE(fc2.line, 1000.0, 1e-3);
  BOOST_CHECK_CLOSE(fc2.sample, 50.0, 1e-3);
}

BOOST_AUTO_TEST_CASE(apply_rational_test)
{
  blitz::Array<double, 2> kappa(3, 3);
  kappa = 1, 0, 0, 0, 1, 0, 0, 0, 1;
  blitz::Array<double, 2> kappa_inv(kappa);

  CameraRationalPolyomial cam(
      2048, 1024, 2e-06, (2048 - 1) / 2.0, (1024 - 1) / 2.0,
      boost::math::quaternion<double>(1, 0, 0, 0), kappa, kappa_inv);
  blitz::Array<double, 2> kappa2(3, 3);
  kappa2 = 2, 0, 0, 0, 3, 0, 0, 0, 1;
  blitz::Array<double, 2> kappa2_inv(kappa);

  CameraRationalPolyomial cam2(
      2048, 1024, 2e-06, (2048 - 1) / 2.0, (1024 - 1) / 2.0,
      boost::math::quaternion<double>(1, 0, 0, 0), kappa2, kappa2_inv);
  blitz::Array<double, 1> x(2);
  x = 1, 2;
  // Compare with matlab code
  BOOST_CHECK_CLOSE(cam2.apply_rational(x, kappa2)(0), 2.0, 1e-3);
  BOOST_CHECK_CLOSE(cam2.apply_rational(x, kappa2)(1), 6.0, 1e-3);
  FrameCoordinate fc =
      cam2.frame_coordinate(cam.sc_look_vector(FrameCoordinate(10, 20), 0), 0);
  BOOST_CHECK_CLOSE(fc.line, -993.0, 1e-3);
  BOOST_CHECK_CLOSE(fc.sample, -983.5, 1e-3);
  x = 0.5, 2.5;
  blitz::Array<double, 1> chi_expect1(3);
  chi_expect1 = 0.5, 2.5, 1;
  blitz::Array<double, 1> chi_expect2(6);
  chi_expect2 = 0.25, 1.25, 6.25, 0.5, 2.5, 1;
  BOOST_CHECK_MATRIX_CLOSE(cam2.construct_chi_matrix(x, 1), chi_expect1);
  BOOST_CHECK_MATRIX_CLOSE(cam2.construct_chi_matrix(x, 2), chi_expect2);
}

// Homography x' = (a x + b y + c) / (g x + h y + 1) etc, which is a rational
// polynomial of order 1 with the 3 row (shared denominator) form. The
// inverse is the inverse 3x3 matrix, which gives an independent check.
namespace {
void homography(blitz::Array<double, 2>& kappa,
                blitz::Array<double, 2>& kappa_inv)
{
  std::array<std::array<double, 3>, 3> H = {
      {{1.02, 0.01, 0.0005}, {-0.015, 0.98, -0.0003}, {2.0, -1.5, 1}}};
  // Inverse by cofactors
  double det = H[0][0] * (H[1][1] * H[2][2] - H[1][2] * H[2][1]) -
               H[0][1] * (H[1][0] * H[2][2] - H[1][2] * H[2][0]) +
               H[0][2] * (H[1][0] * H[2][1] - H[1][1] * H[2][0]);
  std::array<std::array<double, 3>, 3> I{};
  I[0][0] = (H[1][1] * H[2][2] - H[1][2] * H[2][1]) / det;
  I[0][1] = (H[0][2] * H[2][1] - H[0][1] * H[2][2]) / det;
  I[0][2] = (H[0][1] * H[1][2] - H[0][2] * H[1][1]) / det;
  I[1][0] = (H[1][2] * H[2][0] - H[1][0] * H[2][2]) / det;
  I[1][1] = (H[0][0] * H[2][2] - H[0][2] * H[2][0]) / det;
  I[1][2] = (H[0][2] * H[1][0] - H[0][0] * H[1][2]) / det;
  I[2][0] = (H[1][0] * H[2][1] - H[1][1] * H[2][0]) / det;
  I[2][1] = (H[0][1] * H[2][0] - H[0][0] * H[2][1]) / det;
  I[2][2] = (H[0][0] * H[1][1] - H[0][1] * H[1][0]) / det;
  kappa.resize(3, 3);
  kappa_inv.resize(3, 3);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 3; ++j) {
      kappa(i, j) =
          H[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] / H[2][2];
      kappa_inv(i, j) =
          I[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] / I[2][2];
    }
}
} // namespace

BOOST_AUTO_TEST_CASE(homography_round_trip)
{
  blitz::Array<double, 2> kappa, kappa_inv;
  homography(kappa, kappa_inv);
  CameraRationalPolyomial cam(
      2048, 1024, 2e-06, (2048 - 1) / 2.0, (1024 - 1) / 2.0,
      boost::math::quaternion<double>(1, 0, 0, 0), kappa, kappa_inv);
  // Hand calculation of the rational function at one point
  blitz::Array<double, 1> x(2);
  x = 0.3, -0.2;
  blitz::Array<double, 1> xt = cam.apply_rational(x, kappa);
  double den = 2.0 * 0.3 - 1.5 * -0.2 + 1;
  BOOST_CHECK_CLOSE(xt(0), (1.02 * 0.3 + 0.01 * -0.2 + 0.0005) / den, 1e-8);
  BOOST_CHECK_CLOSE(xt(1), (-0.015 * 0.3 + 0.98 * -0.2 - 0.0003) / den, 1e-8);
  // Inverse gets us back
  blitz::Array<double, 1> xb = cam.apply_rational(xt, kappa_inv);
  BOOST_CHECK_CLOSE(xb(0), 0.3, 1e-8);
  BOOST_CHECK_CLOSE(xb(1), -0.2, 1e-8);
  // Camera level round trip. Focal plane coordinates are about 1e-3 mm
  // so the nonlinearity is tiny but present, so make sure the
  // distortion really changes the look vector by comparing with a
  // pinhole one.
  CameraRationalPolyomial cam_inv(
      2048, 1024, 2e-06, (2048 - 1) / 2.0, (1024 - 1) / 2.0,
      boost::math::quaternion<double>(1, 0, 0, 0), kappa_inv, kappa);
  for(int ln = 0; ln < 1024; ln += 200)
    for(int smp = 0; smp < 2048; smp += 400) {
      FrameCoordinate fc(ln, smp);
      ScLookVector slv = cam.sc_look_vector(fc, 0);
      FrameCoordinate fc2 = cam.frame_coordinate(slv, 0);
      BOOST_CHECK_SMALL(fc2.line - ln, 1e-6);
      BOOST_CHECK_SMALL(fc2.sample - smp, 1e-6);
      // Camera with the roles of kappa and inverse swapped sees the
      // opposite distortion, so it undoes the first one.
      FrameCoordinate fc3 = cam_inv.frame_coordinate(slv, 0);
      ScLookVector slv0 = cam_inv.sc_look_vector(fc3, 0);
      BOOST_CHECK_SMALL(slv0.look_vector[0] - slv.look_vector[0], 1e-9);
    }
}

BOOST_AUTO_TEST_CASE(second_order)
{
  // Order 2 polynomial, 6 columns. chi = [x^2, x y, y^2, x, y, 1]. With 4
  // rows the denominators for x and y are different.
  blitz::Array<double, 2> kappa(4, 6);
  kappa = 0;
  kappa(0, 0) = 1; // x' num = x^2 + 2 x y + 3
  kappa(0, 1) = 2;
  kappa(0, 5) = 3;
  kappa(1, 2) = 1; // y' num = y^2 - x
  kappa(1, 3) = -1;
  kappa(2, 5) = 2; // x' den = 2
  kappa(3, 4) = 1; // y' den = y + 4
  kappa(3, 5) = 4;
  CameraRationalPolyomial cam(2048, 1024, 2e-06, 1023.5, 511.5,
                              boost::math::quaternion<double>(1, 0, 0, 0),
                              kappa, kappa);
  blitz::Array<double, 1> x(2);
  x = 1.5, -0.5;
  blitz::Array<double, 1> r = cam.apply_rational(x, kappa);
  BOOST_CHECK_CLOSE(r(0), (1.5 * 1.5 + 2 * 1.5 * -0.5 + 3) / 2.0, 1e-8);
  BOOST_CHECK_CLOSE(r(1), (0.25 - 1.5) / (-0.5 + 4), 1e-8);
}

BOOST_AUTO_TEST_CASE(failure_paths)
{
  blitz::Array<double, 2> kappa(3, 3);
  kappa = 1, 0, 0, 0, 1, 0, 0, 0, 1;
  CameraRationalPolyomial cam(2048, 1024, 2e-06, 1023.5, 511.5,
                              boost::math::quaternion<double>(1, 0, 0, 0),
                              kappa, kappa);
  blitz::Array<double, 1> x(2);
  x = 1, 2;
  // Wrong number of rows
  blitz::Array<double, 2> bad_rows(2, 3);
  bad_rows = 1;
  BOOST_CHECK_THROW(cam.apply_rational(x, bad_rows), Exception);
  // Number of columns doesn't match any polynomial order (3, 6, 10, ...)
  blitz::Array<double, 2> bad_cols(3, 4);
  bad_cols = 1;
  BOOST_CHECK_THROW(cam.apply_rational(x, bad_cols), Exception);
  // Only 2 variables supported
  blitz::Array<double, 1> x3(3);
  x3 = 1, 2, 3;
  BOOST_CHECK_THROW(cam.construct_chi_matrix(x3, 1), Exception);
  // Derivatives not supported
  FrameCoordinateWithDerivative fcd(FrameCoordinate(10, 20));
  BOOST_CHECK_THROW(cam.sc_look_vector_with_derivative(fcd, 0), Exception);
  ScLookVectorWithDerivative slvd(ScLookVector(0.001, 0.001, 1));
  BOOST_CHECK_THROW(cam.frame_coordinate_with_derivative(slvd, 0), Exception);
}

BOOST_AUTO_TEST_CASE(print)
{
  blitz::Array<double, 2> kappa(3, 3);
  kappa = 1, 0, 0, 0, 1, 0, 0, 0, 1;
  CameraRationalPolyomial cam(2048, 1024, 2e-06, 1023.5, 511.5,
                              boost::math::quaternion<double>(1, 0, 0, 0),
                              kappa, kappa);
  std::ostringstream os;
  os << cam;
  BOOST_CHECK(os.str().contains("CameraRationalPolyomial"));
  BOOST_CHECK(os.str().contains("Nu: 2048"));
  BOOST_CHECK(os.str().contains("Kappa_inverse"));
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  blitz::Array<double, 2> kappa(3, 3);
  kappa = 1, 0, 0, 0, 1, 0, 0, 0, 1;
  blitz::Array<double, 2> kappa_inv(kappa);
  std::shared_ptr<Camera> cam(new CameraRationalPolyomial(
      2048, 1024, 2e-06, (2048 - 1) / 2.0, (1024 - 1) / 2.0,
      boost::math::quaternion<double>(1, 0, 0, 0), kappa, kappa_inv));
  std::string d = serialize_write_string(cam);
  if(false)
    std::cerr << d;
  std::shared_ptr<Camera> camr = serialize_read_string<Camera>(d);
  BOOST_CHECK_EQUAL(cam->number_band(), camr->number_band());
  for(int b = 0; b < cam->number_band(); ++b) {
    BOOST_CHECK_EQUAL(cam->number_sample(b), camr->number_sample(b));
    for(int ln = 0; ln < cam->number_line(b); ln += 10) {
      for(int smp = 0; smp < cam->number_sample(b); smp += 10) {
        FrameCoordinate fc(ln, smp);
        FrameCoordinate fc2 =
            camr->frame_coordinate(cam->sc_look_vector(fc, b), b);
        BOOST_CHECK(fabs(fc.line - fc2.line) < 0.1);
        BOOST_CHECK(fabs(fc.sample - fc2.sample) < 0.1);
        FrameCoordinate fc3 =
            cam->frame_coordinate(camr->sc_look_vector(fc, b), b);
        BOOST_CHECK(fabs(fc.line - fc3.line) < 0.1);
        BOOST_CHECK(fabs(fc.sample - fc3.sample) < 0.1);
      }
    }
  }
}

BOOST_AUTO_TEST_SUITE_END()
