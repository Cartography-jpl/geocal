#include "unit_test_support.h"
#include "galileo_camera.h"
#include "derivative_test_support.h"
#include <sstream>
#include <array>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(galileo_camera, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  GalileoCamera cam;
  BOOST_CHECK_CLOSE(cam.focal_length(), 1501.039, 1e-4);
  BOOST_CHECK_CLOSE(cam.line_pitch(), 15.24e-3, 1e-4);
  BOOST_CHECK_CLOSE(cam.sample_pitch(), 15.24e-3, 1e-4);
  BOOST_CHECK_CLOSE(cam.principal_point(0).line, 399, 1e-4);
  BOOST_CHECK_CLOSE(cam.principal_point(0).sample, 399, 1e-4);
  BOOST_CHECK_EQUAL(cam.number_line(0), 800);
  BOOST_CHECK_EQUAL(cam.number_sample(0), 800);
  BOOST_CHECK_EQUAL(cam.number_band(), 1);
  FrameCoordinate fc(0, 0);
  BOOST_CHECK(fabs(cam.frame_coordinate(cam.sc_look_vector(fc, 0), 0).line -
                   fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam.frame_coordinate(cam.sc_look_vector(fc, 0), 0).sample -
                   fc.sample) < 1e-6);
  fc = FrameCoordinate(399, 399);
  BOOST_CHECK(fabs(cam.frame_coordinate(cam.sc_look_vector(fc, 0), 0).line -
                   fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam.frame_coordinate(cam.sc_look_vector(fc, 0), 0).sample -
                   fc.sample) < 1e-6);
  fc = FrameCoordinate(799, 799);
  BOOST_CHECK(fabs(cam.frame_coordinate(cam.sc_look_vector(fc, 0), 0).line -
                   fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam.frame_coordinate(cam.sc_look_vector(fc, 0), 0).sample -
                   fc.sample) < 1e-6);
}

BOOST_AUTO_TEST_CASE(nonlinearity)
{
  // The camera has a cubic radial correction, R = r + a r^3, with r the ideal
  // distance from the field of view center in pixels and R the actual
  // distance (a = 6.58e-9 from the spice kernel gll36001.ti). Check the look
  // vector against this hand calculation, independent of the code.
  GalileoCamera cam;
  const double a = 6.58e-9;
  FrameCoordinate fc(0, 0);
  ScLookVector sl = cam.sc_look_vector(fc, 0);
  double r = sqrt((fc.line - 399) * (fc.line - 399) +
                  (fc.sample - 399) * (fc.sample - 399));
  double R = r + a * r * r * r;
  // The twist is a rotation about the boresight, so it doesn't change the
  // radial distance in the focal plane.
  double Rcalc = sqrt(sl.look_vector[0] * sl.look_vector[0] +
                      sl.look_vector[1] * sl.look_vector[1]) /
                 sl.look_vector[2] * cam.focal_length() / 15.24e-3;
  BOOST_CHECK_CLOSE(Rcalc, R, 1e-6);
  // The correction is significant (about 1.2 pixels in the corner).
  BOOST_CHECK(R - r > 1.0);
}

BOOST_AUTO_TEST_CASE(round_trip)
{
  GalileoCamera cam;
  // Includes points near the principal point, where there is special
  // handling to avoid divide by zero.
  const auto ls = std::to_array<double>(
      {0, 100.5, 398.999, 399, 399.001, 399.005, 500, 799});
  const auto ss = std::to_array<double>({0, 50, 399, 399.003, 650.25, 799});
  for(double l : ls)
    for(double s : ss) {
      FrameCoordinate fc(l, s);
      FrameCoordinate fc2 = cam.frame_coordinate(cam.sc_look_vector(fc, 0), 0);
      BOOST_CHECK_SMALL(fc2.line - l, 1e-6);
      BOOST_CHECK_SMALL(fc2.sample - s, 1e-6);
      // And with derivatives (value part only)
      FrameCoordinateWithDerivative fcd = cam.frame_coordinate_with_derivative(
          cam.sc_look_vector_with_derivative(FrameCoordinateWithDerivative(fc),
                                             0),
          0);
      BOOST_CHECK_SMALL(fcd.line.value() - l, 1e-6);
      BOOST_CHECK_SMALL(fcd.sample.value() - s, 1e-6);
    }
}

BOOST_AUTO_TEST_CASE(focal_plane_center)
{
  // At the principal point the look vector is along the boresight
  GalileoCamera cam;
  boost::math::quaternion<double> dcs = cam.focal_plane_to_dcs(0, 0, 0);
  BOOST_CHECK_SMALL(dcs.R_component_2(), 1e-12);
  BOOST_CHECK_SMALL(dcs.R_component_3(), 1e-12);
  BOOST_CHECK_CLOSE(dcs.R_component_4(), cam.focal_length(), 1e-8);
  double x, y;
  cam.dcs_to_focal_plane(0, dcs, x, y);
  BOOST_CHECK_SMALL(x, 1e-12);
  BOOST_CHECK_SMALL(y, 1e-12);
}

BOOST_AUTO_TEST_CASE(frame_coordinate_derivative)
{
  // Derivative of the frame coordinate with respect to the look vector,
  // compared to finite differences.
  GalileoCamera cam;
  FrameCoordinate fc(100, 700);
  ScLookVector sl = cam.sc_look_vector(fc, 0);
  std::vector<double> x(3);
  for(std::size_t i = 0; i < 3; ++i)
    x[i] = sl.look_vector[i];
  for(int k = 0; k < 2; ++k) {
    auto f = [&](const std::vector<AutoDerivative<double>>& v) {
      FrameCoordinateWithDerivative r = cam.frame_coordinate_with_derivative(
          ScLookVectorWithDerivative(v[0], v[1], v[2]), 0);
      return k == 0 ? r.line : r.sample;
    };
    check_derivative(f, x, 1e-5, 1e-6, "galileo frame_coordinate");
  }
}

BOOST_AUTO_TEST_CASE(print)
{
  GalileoCamera cam;
  std::ostringstream os;
  os << cam;
  BOOST_CHECK(os.str().contains("Galileo camera"));
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;

  std::shared_ptr<Camera> cam(new GalileoCamera());
  FrameCoordinate f1(1, 2);
  ScLookVector sl = cam->sc_look_vector(f1, 0);
  std::string d = serialize_write_string(cam);
  if(false)
    std::cerr << d;
  std::shared_ptr<GalileoCamera> camr = serialize_read_string<GalileoCamera>(d);
  FrameCoordinate f2 = camr->frame_coordinate(sl, 0);
  BOOST_CHECK_CLOSE(f2.line, f1.line, 1e-4);
  BOOST_CHECK_CLOSE(f2.sample, f1.sample, 1e-4);
  BOOST_CHECK_CLOSE(camr->focal_length(), 1501.039, 1e-4);
  BOOST_CHECK_CLOSE(camr->line_pitch(), 15.24e-3, 1e-4);
  BOOST_CHECK_CLOSE(camr->sample_pitch(), 15.24e-3, 1e-4);
  BOOST_CHECK_CLOSE(camr->principal_point(0).line, 399, 1e-4);
  BOOST_CHECK_CLOSE(camr->principal_point(0).sample, 399, 1e-4);
  BOOST_CHECK_EQUAL(camr->number_line(0), 800);
  BOOST_CHECK_EQUAL(camr->number_sample(0), 800);
  BOOST_CHECK_EQUAL(camr->number_band(), 1);
}

BOOST_AUTO_TEST_SUITE_END()
