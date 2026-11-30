#include "unit_test_support.h"
#include "argus_camera.h"
#include "ecr.h"
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(argus_camera, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  // Not actually used anymore, we hardwire the line and sample pitch.
  //   std::string fname = std::string(getenv("srcdir")) +
  //     "/test_data/argus_camera6.jpg";
  ArgusCamera cam(10);
  BOOST_CHECK_CLOSE(cam.focal_length(), 400.0, 1e-4);
  BOOST_CHECK_CLOSE(cam.line_pitch(), 0.00641026, 1e-4);
  BOOST_CHECK_CLOSE(cam.sample_pitch(), 0.00641026, 1e-4);
  FrameCoordinate fc1(cam.number_line(0) / 2.0, cam.number_sample(0) / 2.0);
  BOOST_CHECK_CLOSE(
      fc1.line, cam.frame_coordinate(cam.sc_look_vector(fc1, 0), 0).line, 1e-4);
  BOOST_CHECK_CLOSE(fc1.sample,
                    cam.frame_coordinate(cam.sc_look_vector(fc1, 0), 0).sample,
                    1e-4);
  ScLookVector slv = cam.sc_look_vector(fc1, 0);
  BOOST_CHECK_CLOSE(slv.direction()[0], 0.0, 1e-4);
  BOOST_CHECK_CLOSE(slv.direction()[1], 0.0, 1e-4);
  BOOST_CHECK_CLOSE(slv.direction()[2], 1.0, 1e-4);
  FrameCoordinate fc2(1, 1);
  BOOST_CHECK_CLOSE(
      fc2.line, cam.frame_coordinate(cam.sc_look_vector(fc2, 0), 0).line, 1e-4);
  BOOST_CHECK_CLOSE(fc2.sample,
                    cam.frame_coordinate(cam.sc_look_vector(fc2, 0), 0).sample,
                    1e-4);
  slv = cam.sc_look_vector(fc2, 0);
  BOOST_CHECK_CLOSE(slv.direction()[0], 0.0372854, 1e-4);
  BOOST_CHECK_CLOSE(slv.direction()[1], -0.0390369, 1e-4);
  BOOST_CHECK_CLOSE(slv.direction()[2], 0.998542, 1e-4);
}

BOOST_AUTO_TEST_CASE(pinhole_geometry_and_print)
{
  ArgusCamera cam(10, 20, 30, 400.0);
  BOOST_CHECK_EQUAL(cam.number_line(0), 3744);
  BOOST_CHECK_EQUAL(cam.number_sample(0), 5616);
  BOOST_CHECK_CLOSE(cam.yaw(), 10, 1e-8);
  BOOST_CHECK_CLOSE(cam.pitch(), 20, 1e-8);
  BOOST_CHECK_CLOSE(cam.roll(), 30, 1e-8);
  // Sensor size is 36 x 24 mm
  BOOST_CHECK_CLOSE(cam.sample_pitch() * cam.number_sample(0), 36.0, 1e-8);
  BOOST_CHECK_CLOSE(cam.line_pitch() * cam.number_line(0), 24.0, 1e-8);
  // Pinhole camera: a pixel n pixels from the center along either axis is
  // an angle atan(n * pitch / focal_length) from the center look vector.
  // The angle doesn't depend on the rotation of the camera.
  ScLookVector c = cam.sc_look_vector(
      FrameCoordinate(cam.number_line(0) / 2.0, cam.number_sample(0) / 2.0), 0);
  ScLookVector l =
      cam.sc_look_vector(FrameCoordinate(cam.number_line(0) / 2.0 + 300,
                                         cam.number_sample(0) / 2.0),
                         0);
  ScLookVector s =
      cam.sc_look_vector(FrameCoordinate(cam.number_line(0) / 2.0,
                                         cam.number_sample(0) / 2.0 - 500),
                         0);
  auto ang = [](const ScLookVector& a, const ScLookVector& b) {
    return acos(a.direction()[0] * b.direction()[0] +
                a.direction()[1] * b.direction()[1] +
                a.direction()[2] * b.direction()[2]);
  };
  BOOST_CHECK_CLOSE(ang(c, l), atan(300 * cam.line_pitch() / 400.0), 1e-6);
  BOOST_CHECK_CLOSE(ang(c, s), atan(500 * cam.sample_pitch() / 400.0), 1e-6);
  // Round trip off the center
  FrameCoordinate f1(100.5, 4000.25);
  FrameCoordinate f2 = cam.frame_coordinate(cam.sc_look_vector(f1, 0), 0);
  BOOST_CHECK_CLOSE(f2.line, f1.line, 1e-6);
  BOOST_CHECK_CLOSE(f2.sample, f1.sample, 1e-6);
  BOOST_CHECK_THROW(cam.frame_coordinate(c, 1), Exception);
  std::ostringstream os;
  os << cam;
  BOOST_CHECK(os.str().contains("ArgusCamera:"));
  BOOST_CHECK(os.str().contains("Focal length:    400 mm"));
  BOOST_CHECK(os.str().contains("Yaw:             10 deg"));
}

// frame_coordinate uses the principal point, as sc_look_vector does: it is
// a fitted parameter (finding 37: it used the image centre, so after the
// principal point moved by 10 pixels the round trip was 10 pixels off).
BOOST_AUTO_TEST_CASE(principal_point_round_trip)
{
  ArgusCamera cam(10, 20, 30, 400.0);
  FrameCoordinate p = cam.principal_point(0);
  cam.principal_point(0, FrameCoordinate(p.line + 10, p.sample - 7));
  FrameCoordinate f1(100, 200);
  FrameCoordinate f2 = cam.frame_coordinate(cam.sc_look_vector(f1, 0), 0);
  BOOST_CHECK(fabs(f2.line - f1.line) < 1e-6);
  BOOST_CHECK(fabs(f2.sample - f1.sample) < 1e-6);
  // And the same as the derivative form, which QuaternionCamera provides
  FrameCoordinateWithDerivative f3 = cam.frame_coordinate_with_derivative(
      cam.sc_look_vector_with_derivative(FrameCoordinateWithDerivative(f1), 0),
      0);
  BOOST_CHECK(fabs(f3.line.value() - f1.line) < 1e-6);
  BOOST_CHECK(fabs(f3.sample.value() - f1.sample) < 1e-6);
}

// The fit flags are the QuaternionCamera ones. The parameter mask used to be
// left empty, so these read past the end (a segfault from python).
BOOST_AUTO_TEST_CASE(fit_flags)
{
  ArgusCamera cam;
  BOOST_CHECK_EQUAL(cam.parameter_mask().rows(), 8);
  BOOST_CHECK(cam.fit_epsilon());
  BOOST_CHECK(cam.fit_focal_length());
  cam.fit_focal_length(false);
  BOOST_CHECK(!cam.fit_focal_length());
  BOOST_CHECK_EQUAL(cam.parameter_subset().rows(), 7);
}

// An archive from before 2.0 has an empty parameter mask; loading it gives
// the QuaternionCamera one.
BOOST_AUTO_TEST_CASE(fit_flags_old_archive)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<ArgusCamera> cam = serialize_read<ArgusCamera>(
      test_data_dir() + "argus_camera_before_2_0.xml");
  BOOST_CHECK_EQUAL(cam->parameter_mask().rows(), 8);
  BOOST_CHECK(cam->fit_epsilon());
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;

  std::shared_ptr<Camera> cam(new ArgusCamera(10));
  FrameCoordinate f1(1, 2);
  ScLookVector sl = cam->sc_look_vector(f1, 0);
  std::string d = serialize_write_string(cam);
  if(false)
    std::cerr << d;
  std::shared_ptr<ArgusCamera> camr = serialize_read_string<ArgusCamera>(d);
  FrameCoordinate f2 = camr->frame_coordinate(sl, 0);
  FrameCoordinate f3 = cam->frame_coordinate(sl, 0);
  BOOST_CHECK_CLOSE(f2.line, f1.line, 1e-4);
  BOOST_CHECK_CLOSE(f2.sample, f1.sample, 1e-4);
  BOOST_CHECK_CLOSE(camr->focal_length(), 400.0, 1e-4);
  BOOST_CHECK_CLOSE(camr->line_pitch(), 0.00641026, 1e-4);
  BOOST_CHECK_CLOSE(camr->sample_pitch(), 0.00641026, 1e-4);
  BOOST_CHECK_EQUAL(camr->number_band(), 1);
}

BOOST_AUTO_TEST_SUITE_END()
