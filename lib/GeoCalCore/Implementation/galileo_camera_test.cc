#include "unit_test_support.h"
#include "galileo_camera.h"
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(galileo_camera, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  GalileoCamera cam;
  BOOST_CHECK_CLOSE(cam.focal_length(), 1501.039, 1e-4);
  BOOST_CHECK_CLOSE(cam.line_pitch(),   15.24e-3, 1e-4);
  BOOST_CHECK_CLOSE(cam.sample_pitch(), 15.24e-3, 1e-4);
  BOOST_CHECK_CLOSE(cam.principal_point(0).line, 399, 1e-4);
  BOOST_CHECK_CLOSE(cam.principal_point(0).sample, 399, 1e-4);
  BOOST_CHECK_EQUAL(cam.number_line(0), 800);
  BOOST_CHECK_EQUAL(cam.number_sample(0), 800);
  BOOST_CHECK_EQUAL(cam.number_band(), 1);
  FrameCoordinate fc(0,0);
  BOOST_CHECK(fabs(cam.frame_coordinate(cam.sc_look_vector(fc, 0), 
	     			       0).line -  fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam.frame_coordinate(cam.sc_look_vector(fc, 0), 
	     			       0).sample -  fc.sample) < 1e-6);
  fc = FrameCoordinate(399,399);
  BOOST_CHECK(fabs(cam.frame_coordinate(cam.sc_look_vector(fc, 0), 
	     			       0).line -  fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam.frame_coordinate(cam.sc_look_vector(fc, 0), 
	     			       0).sample -  fc.sample) < 1e-6);
  fc = FrameCoordinate(799,799);
  BOOST_CHECK(fabs(cam.frame_coordinate(cam.sc_look_vector(fc, 0), 
	     			       0).line -  fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam.frame_coordinate(cam.sc_look_vector(fc, 0), 
	     			       0).sample -  fc.sample) < 1e-6);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;

  boost::shared_ptr<Camera> cam(new GalileoCamera());
  FrameCoordinate f1(1, 2);
  ScLookVector sl = cam->sc_look_vector(f1, 0);
  std::string d = serialize_write_string(cam);
  if(false)
    std::cerr << d;
  boost::shared_ptr<GalileoCamera> camr = 
    serialize_read_string<GalileoCamera>(d);
  FrameCoordinate f2 = camr->frame_coordinate(sl, 0);
  BOOST_CHECK_CLOSE(f2.line, f1.line, 1e-4);
  BOOST_CHECK_CLOSE(f2.sample, f1.sample, 1e-4);
  BOOST_CHECK_CLOSE(camr->focal_length(), 1501.039, 1e-4);
  BOOST_CHECK_CLOSE(camr->line_pitch(),   15.24e-3, 1e-4);
  BOOST_CHECK_CLOSE(camr->sample_pitch(), 15.24e-3, 1e-4);
  BOOST_CHECK_CLOSE(camr->principal_point(0).line, 399, 1e-4);
  BOOST_CHECK_CLOSE(camr->principal_point(0).sample, 399, 1e-4);
  BOOST_CHECK_EQUAL(camr->number_line(0), 800);
  BOOST_CHECK_EQUAL(camr->number_sample(0), 800);
  BOOST_CHECK_EQUAL(camr->number_band(), 1);
}

BOOST_AUTO_TEST_CASE(frame_coordinate_derivative)
{
  // Derivative of the frame coordinate with respect to the look vector,
  // compared to finite differences. The derivative of the nonlinearity
  // correction was left out (backport of the develop_2_0 fix).
  GalileoCamera cam;
  FrameCoordinate fc(100, 700);
  ScLookVector sl = cam.sc_look_vector(fc, 0);
  ScLookVectorWithDerivative sld(AutoDerivative<double>(sl.look_vector[0], 0, 3),
				 AutoDerivative<double>(sl.look_vector[1], 1, 3),
				 AutoDerivative<double>(sl.look_vector[2], 2, 3));
  FrameCoordinateWithDerivative fcd = cam.frame_coordinate_with_derivative(sld, 0);
  double eps = 1e-5 * sl.length();
  for(int i = 0; i < 3; ++i) {
    ScLookVector sl2 = sl;
    sl2.look_vector[i] += eps;
    FrameCoordinate fc2 = cam.frame_coordinate(sl2, 0);
    ScLookVector sl3 = sl;
    sl3.look_vector[i] -= eps;
    FrameCoordinate fc3 = cam.frame_coordinate(sl3, 0);
    double dline = (fc2.line - fc3.line) / (2 * eps);
    double dsamp = (fc2.sample - fc3.sample) / (2 * eps);
    BOOST_CHECK_CLOSE(fcd.line.gradient()(i), dline, 1e-3);
    BOOST_CHECK_CLOSE(fcd.sample.gradient()(i), dsamp, 1e-3);
  }
}

BOOST_AUTO_TEST_SUITE_END()

