#include "unit_test_support.h"
#include "sensrb_camera.h"
#include <iostream>
#include <sstream>
#include <memory>
#include <array>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(sensrb_camera, GlobalFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  // Dummy Test
  SensrbCamera cam(boost::math::quaternion<double>(1, 0, 0, 0), 1.0, 2.0, 3.0,
                   4.0, 5.0, 6.0, 7.0, 3000.0, 2048, 1024, 18e-6, 21e-6,
                   123.8e-3, FrameCoordinate(2048 / 2, 1024 / 2));
  //std::cerr << cam << "\n";

  // blitz::Array<double, 2> kappa(3,3);
  // kappa = 1, 0, 0,
  //         0, 1, 0,
  //         0, 0, 1;
  // blitz::Array<double, 2> kappa_inv(kappa);

  // CameraRationalPolyomial cam(2048,1024,2e-06,(2048-1)/2.0,(1024-1)/2.0,
  // 			      boost::math::quaternion<double>(1,0,0,0),
  // 			      kappa, kappa_inv);
  // // These are values we got from the matlab code (see
  // // compare_burl_matlab_test.py in the python code)
  // ScLookVector slv = cam.sc_look_vector(FrameCoordinate(10, 20), 0);
  // ScLookVector slv2 = cam.sc_look_vector(FrameCoordinate(1000, 50), 0);
  // BOOST_CHECK_CLOSE(slv.direction()[0], -0.00200699, 1e-3);
  // BOOST_CHECK_CLOSE(slv.direction()[1], -0.001003, 1e-3);
  // BOOST_CHECK_CLOSE(slv.direction()[2], 0.999997, 1e-3);
  // BOOST_CHECK_CLOSE(slv2.direction()[0], -0.001947, 1e-3);
  // BOOST_CHECK_CLOSE(slv2.direction()[1], 0.000976998, 1e-3);
  // BOOST_CHECK_CLOSE(slv2.direction()[2], 0.999998, 1e-3);
  // FrameCoordinate fc = cam.frame_coordinate(slv, 0);
  // FrameCoordinate fc2 = cam.frame_coordinate(slv2, 0);
  // BOOST_CHECK_CLOSE(fc.line, 10.0, 1e-3);
  // BOOST_CHECK_CLOSE(fc.sample, 20.0, 1e-3);
  // BOOST_CHECK_CLOSE(fc2.line, 1000.0, 1e-3);
  // BOOST_CHECK_CLOSE(fc2.sample, 50.0, 1e-3);
}

BOOST_AUTO_TEST_CASE(simple_camera_test)
{
  // Comare with SimpleCamera. For SENSRB, line is +y direction and
  // for simple camera +x. Just change the default for SENSRB so we
  // can compare
  SensrbCamera cam(boost::math::quaternion<double>(1, 0, 0, 0), 0, 0, 0, 0, 0,
                   0, 0, 3000, 10, 1504, 18e-6, 21e-6, 123.8e-3,
                   FrameCoordinate(10.0 / 2, 1504.0 / 2), "VIS", "20000101",
                   QuaternionCamera::LINE_IS_X,
                   QuaternionCamera::INCREASE_IS_POSITIVE,
                   QuaternionCamera::INCREASE_IS_POSITIVE);
  cam.frame_to_sc(boost::math::quaternion<double>(1, 0, 0, 0));
  SimpleCamera cam2(0, 0, 0, 123.8e-3, 18e-6, 21e-6, 10, 1504);
  BOOST_CHECK_EQUAL(cam.number_band(), 1);
  BOOST_CHECK_EQUAL(cam.number_line(0), 10);
  BOOST_CHECK_EQUAL(cam.number_sample(0), 1504);
  FrameCoordinate f1(1, 2);
  ScLookVector sl = cam.sc_look_vector(f1, 0);
  FrameCoordinate f2 = cam.frame_coordinate(sl, 0);
  BOOST_CHECK_CLOSE(f2.line, f1.line, 1e-4);
  BOOST_CHECK_CLOSE(f2.sample, f1.sample, 1e-4);
  BOOST_CHECK_CLOSE(cam.frame_line_coordinate(sl, 0), f1.line, 1e-4);
  FrameCoordinateWithDerivative f1d(AutoDerivative<double>(1, 0, 2),
                                    AutoDerivative<double>(2, 1, 2));
  ScLookVectorWithDerivative sld = cam.sc_look_vector_with_derivative(f1d, 0);
  FrameCoordinateWithDerivative f2d =
      cam.frame_coordinate_with_derivative(sld, 0);
  BOOST_CHECK_CLOSE(sld.look_vector[0].value(), sl.look_vector[0], 1e-4);
  BOOST_CHECK_CLOSE(sld.look_vector[1].value(), sl.look_vector[1], 1e-4);
  BOOST_CHECK_CLOSE(sld.look_vector[2].value(), sl.look_vector[2], 1e-4);
  double eps = 0.01;
  ScLookVector slv2 = cam.sc_look_vector(FrameCoordinate(1 + eps, 2), 0);
  BOOST_CHECK_CLOSE(sld.look_vector[0].gradient()(0),
                    (slv2.look_vector[0] - sl.look_vector[0]) / eps, 1e-4);

  // Compare with simple camera
  for(int l = 0; l < 10; ++l)
    for(int s = 1; s < 1504; ++s) {
      FrameCoordinate fc1(l, s);
      ScLookVector sl_inner = cam.sc_look_vector(fc1, 0);
      FrameCoordinate fc2 = cam2.frame_coordinate(sl_inner, 0);
      BOOST_CHECK_CLOSE(fc2.line, fc1.line, 1e-4);
      BOOST_CHECK_CLOSE(fc2.sample, fc1.sample, 1e-4);
      ScLookVector sl2 = cam2.sc_look_vector(fc1, 0);
      FrameCoordinate fc3 = cam.frame_coordinate(sl_inner, 0);
      BOOST_CHECK_CLOSE(fc3.line, fc1.line, 1e-4);
      BOOST_CHECK_CLOSE(fc3.sample, fc1.sample, 1e-4);
    }
}
BOOST_AUTO_TEST_CASE(accessors)
{
  SensrbCamera cam(boost::math::quaternion<double>(1, 0, 0, 0), 1.0, 2.0, 3.0,
                   4.0, 5.0, 6.0, 7.0, 3000.0, 2048, 1024, 18e-6, 21e-6,
                   123.8e-3, FrameCoordinate(1024, 512), "IR", "20240102");
  BOOST_CHECK_EQUAL(cam.p_distort().rows(), 7);
  BOOST_CHECK_CLOSE(cam.k1(), 1.0, 1e-8);
  BOOST_CHECK_CLOSE(cam.k2(), 2.0, 1e-8);
  BOOST_CHECK_CLOSE(cam.k3(), 3.0, 1e-8);
  BOOST_CHECK_CLOSE(cam.p1(), 4.0, 1e-8);
  BOOST_CHECK_CLOSE(cam.p2(), 5.0, 1e-8);
  BOOST_CHECK_CLOSE(cam.b1(), 6.0, 1e-8);
  BOOST_CHECK_CLOSE(cam.b2(), 7.0, 1e-8);
  BOOST_CHECK_CLOSE(cam.radial_distort_limit(), 3000.0, 1e-8);
  BOOST_CHECK_EQUAL(cam.detection_type(), "IR");
  BOOST_CHECK_EQUAL(cam.calibration_date(), "20240102");
  // Each distortion setter notifies the camera's observers (finding 65)
  CountObserver<Camera> obs;
  cam.add_observer(obs);
  cam.k1(0.1);
  cam.k2(0.2);
  cam.k3(0.3);
  cam.p1(0.4);
  cam.p2(0.5);
  cam.b1(0.6);
  cam.b2(0.7);
  cam.radial_distort_limit(10.0);
  BOOST_CHECK_EQUAL(obs.count, 8);
  cam.detection_type("VIS");
  cam.calibration_date("19990101");
  blitz::Array<double, 1> pexp(7);
  pexp = 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7;
  BOOST_CHECK_MATRIX_CLOSE(cam.p_distort(), pexp);
  BOOST_CHECK_CLOSE(cam.radial_distort_limit(), 10.0, 1e-8);
  BOOST_CHECK_EQUAL(cam.detection_type(), "VIS");
  BOOST_CHECK_EQUAL(cam.calibration_date(), "19990101");
}

BOOST_AUTO_TEST_CASE(default_conventions)
{
  // SENSRB default: line is +y, sample is -x. With identity frame_to_sc, the
  // look vector for a point at +1 line and +1 sample from the principal
  // point has +y and -x components.
  SensrbCamera cam(boost::math::quaternion<double>(1, 0, 0, 0), 0, 0, 0, 0, 0,
                   0, 0, 3000, 100, 200, 0.01, 0.02, 100.0,
                   FrameCoordinate(50, 100));
  BOOST_CHECK(cam.frame_convention() == QuaternionCamera::LINE_IS_Y);
  ScLookVector sl = cam.sc_look_vector(FrameCoordinate(51, 101), 0);
  // 1 pixel * pitch / focal length
  BOOST_CHECK_CLOSE(sl.look_vector[1] / sl.look_vector[2], 0.01 / 100.0, 1e-6);
  BOOST_CHECK_CLOSE(sl.look_vector[0] / sl.look_vector[2], -0.02 / 100.0, 1e-6);
  FrameCoordinate fc = cam.frame_coordinate(sl, 0);
  BOOST_CHECK_CLOSE(fc.line, 51, 1e-6);
  BOOST_CHECK_CLOSE(fc.sample, 101, 1e-6);
  std::ostringstream os;
  os << cam;
  BOOST_CHECK(os.str().contains("SensrbCamera"));
  BOOST_CHECK(os.str().contains("LINE_IS_Y"));
  BOOST_CHECK(os.str().contains("Detection type:   VIS"));
}

BOOST_AUTO_TEST_CASE(nonzero_distortion_not_supported)
{
  // Radial/decentering distortion isn't implemented yet, so any nonzero
  // coefficient is a failure rather than silently ignored.
  for(int i = 0; i < 7; ++i) {
    SensrbCamera cam(boost::math::quaternion<double>(1, 0, 0, 0), 0, 0, 0, 0, 0,
                     0, 0, 3000, 100, 200, 0.01, 0.02, 100.0,
                     FrameCoordinate(50, 100));
    // Sanity: works with zero distortion
    BOOST_CHECK_NO_THROW(cam.sc_look_vector(FrameCoordinate(1, 2), 0));
    switch(i) {
    case 0:
      cam.k1(1e-3);
      break;
    case 1:
      cam.k2(1e-3);
      break;
    case 2:
      cam.k3(1e-3);
      break;
    case 3:
      cam.p1(1e-3);
      break;
    case 4:
      cam.p2(1e-3);
      break;
    case 5:
      cam.b1(1e-3);
      break;
    default:
      cam.b2(1e-3);
      break;
    }
    BOOST_CHECK_THROW(cam.sc_look_vector(FrameCoordinate(1, 2), 0), Exception);
    BOOST_CHECK_THROW(cam.frame_coordinate(ScLookVector(0.001, 0.001, 1), 0),
                      Exception);
    BOOST_CHECK_THROW(
        cam.sc_look_vector_with_derivative(
            FrameCoordinateWithDerivative(FrameCoordinate(1, 2)), 0),
        Exception);
    BOOST_CHECK_THROW(
        cam.frame_coordinate_with_derivative(
            ScLookVectorWithDerivative(ScLookVector(0.001, 0.001, 1)), 0),
        Exception);
  }
}

BOOST_AUTO_TEST_CASE(sensor_angle)
{
  // All angles zero gives a fixed rotation, from m_sen_to_cam = (0.5, 0.5, 0.5,
  // -0.5), conjugated.
  boost::math::quaternion<double> q0 =
      SensrbCamera::sensor_angle_to_quaternion(0, 0, 0);
  BOOST_CHECK_CLOSE(q0.R_component_1(), 0.5, 1e-8);
  BOOST_CHECK_CLOSE(q0.R_component_2(), -0.5, 1e-8);
  BOOST_CHECK_CLOSE(q0.R_component_3(), -0.5, 1e-8);
  BOOST_CHECK_CLOSE(q0.R_component_4(), 0.5, 1e-8);
  double a1, a2, a3;
  SensrbCamera::quaternion_to_sensor_angle(q0, a1, a2, a3);
  BOOST_CHECK_SMALL(a1, 1e-8);
  BOOST_CHECK_SMALL(a2, 1e-8);
  BOOST_CHECK_SMALL(a3, 1e-8);
  // Round trip angles -> quaternion -> angles (degrees)
  auto t1 = std::to_array<double>({10.0, -20.0, 35.0, 0.5});
  auto t2 = std::to_array<double>({5.0, 15.0, -30.0, 0.0});
  auto t3 = std::to_array<double>({-7.0, 25.0, 60.0, 89.0});
  for(std::size_t i = 0; i < 4; ++i) {
    boost::math::quaternion<double> q =
        SensrbCamera::sensor_angle_to_quaternion(t1[i], t2[i], t3[i]);
    BOOST_CHECK_CLOSE(norm(q), 1.0, 1e-8);
    SensrbCamera::quaternion_to_sensor_angle(q, a1, a2, a3);
    BOOST_CHECK_SMALL(a1 - t1[i], 1e-8);
    BOOST_CHECK_SMALL(a2 - t2[i], 1e-8);
    BOOST_CHECK_SMALL(a3 - t3[i], 1e-8);
  }
  // Rotation by sensor angle 1 only is a rotation by that angle about a
  // single axis, so the quaternion differs from q0 by an angle of a1.
  boost::math::quaternion<double> q =
      SensrbCamera::sensor_angle_to_quaternion(30.0, 0, 0);
  boost::math::quaternion<double> rel = conj(q0) * q;
  // relative rotation angle = 2 acos(|w|)
  double ang = 2 * acos(fabs(rel.R_component_1())) * 180.0 / Constant::pi;
  BOOST_CHECK_CLOSE(ang, 30.0, 1e-6);
}
BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<Camera> cam(
      new SensrbCamera(boost::math::quaternion<double>(1, 0, 0, 0), 1.0, 2.0,
                       3.0, 4.0, 5.0, 6.0, 7.0, 3000, 2048, 1024, 18e-6, 21e-6,
                       123.8e-3, FrameCoordinate(2048 / 2, 1024 / 2)));
  std::string d = serialize_write_string(cam);
  if(false)
    std::cerr << d;
  std::shared_ptr<SensrbCamera> camr = serialize_read_string<SensrbCamera>(d);
  std::shared_ptr<SensrbCamera> camo =
      std::dynamic_pointer_cast<SensrbCamera>(cam);
  BOOST_CHECK_MATRIX_CLOSE(camo->p_distort(), camr->p_distort());
  BOOST_CHECK_EQUAL(camo->detection_type(), camr->detection_type());
  BOOST_CHECK_EQUAL(camo->calibration_date(), camr->calibration_date());
  BOOST_CHECK_CLOSE(camo->radial_distort_limit(), camr->radial_distort_limit(),
                    1e-8);
  BOOST_CHECK_CLOSE(camr->focal_length(), 123.8e-3, 1e-8);
  BOOST_CHECK_EQUAL(camr->number_line(0), 2048);
  // BOOST_CHECK_EQUAL(cam->number_band(), camr->number_band());
  // for(int b = 0; b < cam->number_band(); ++b) {
  //   BOOST_CHECK_EQUAL(cam->number_sample(b), camr->number_sample(b));
  //   for(double ln = 0; ln < cam->number_line(b); ln += 10) {
  //     for(int smp = 0; smp < cam->number_sample(b); smp += 10) {
  // 	FrameCoordinate fc(ln, smp);
  // 	FrameCoordinate fc2 =
  // 	  camr->frame_coordinate(cam->sc_look_vector(fc, b), b);
  // 	BOOST_CHECK(fabs(fc.line - fc2.line) < 0.1);
  // 	BOOST_CHECK(fabs(fc.sample - fc2.sample) < 0.1);
  // 	FrameCoordinate fc3 =
  // 	  cam->frame_coordinate(camr->sc_look_vector(fc, b), b);
  // 	BOOST_CHECK(fabs(fc.line - fc3.line) < 0.1);
  // 	BOOST_CHECK(fabs(fc.sample - fc3.sample) < 0.1);
  //     }
  //   }
  // }
}

BOOST_AUTO_TEST_SUITE_END()
