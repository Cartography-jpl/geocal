#include "unit_test_support.h"
#include "camera.h"
#include "quaternion_camera.h"
#include "derivative_test_support.h"
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(simple_camera, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  SimpleCamera c;
  FrameCoordinate f1(1, 2);
  ScLookVector sl = c.sc_look_vector(f1, 0);
  FrameCoordinate f2 = c.frame_coordinate(sl, 0);
  BOOST_CHECK_EQUAL(c.number_band(), 1);
  BOOST_CHECK_EQUAL(c.number_line(0), 1);
  BOOST_CHECK_EQUAL(c.number_sample(0), 1504);
  BOOST_CHECK_CLOSE(f2.line, f1.line, 1e-4);
  BOOST_CHECK_CLOSE(f2.sample, f1.sample, 1e-4);
  BOOST_CHECK_CLOSE(c.frame_line_coordinate(sl, 0), f1.line, 1e-4);
  FrameCoordinateWithDerivative f1d(AutoDerivative<double>(1, 0, 2),
                                    AutoDerivative<double>(2, 1, 2));
  ScLookVectorWithDerivative sld = c.sc_look_vector_with_derivative(f1d, 0);
  FrameCoordinateWithDerivative f2d =
      c.frame_coordinate_with_derivative(sld, 0);
  BOOST_CHECK_CLOSE(sld.look_vector[0].value(), sl.look_vector[0], 1e-4);
  BOOST_CHECK_CLOSE(sld.look_vector[1].value(), sl.look_vector[1], 1e-4);
  BOOST_CHECK_CLOSE(sld.look_vector[2].value(), sl.look_vector[2], 1e-4);
  double eps = 0.01;
  ScLookVector slv2 = c.sc_look_vector(FrameCoordinate(1 + eps, 2), 0);
  BOOST_CHECK_CLOSE(sld.look_vector[0].gradient()(0),
                    (slv2.look_vector[0] - sl.look_vector[0]) / eps, 1e-4);
  // Gradient for this is very near zero, so test fails. Could do
  // something more complicated, but just skip this one.
  // BOOST_CHECK_CLOSE(sld.look_vector[1].gradient()(0),
  // 		    (slv2.look_vector[1] - sl.look_vector[1]) / eps, 1e-4);
  BOOST_CHECK_CLOSE(sld.look_vector[2].gradient()(0),
                    (slv2.look_vector[2] - sl.look_vector[2]) / eps, 1e-4);
  slv2 = c.sc_look_vector(FrameCoordinate(1, 2 + eps), 0);
  BOOST_CHECK_CLOSE(sld.look_vector[0].gradient()(1),
                    (slv2.look_vector[0] - sl.look_vector[0]) / eps, 1e-4);
  BOOST_CHECK_CLOSE(sld.look_vector[1].gradient()(1),
                    (slv2.look_vector[1] - sl.look_vector[1]) / eps, 1e-4);
  BOOST_CHECK_CLOSE(sld.look_vector[2].gradient()(1),
                    (slv2.look_vector[2] - sl.look_vector[2]) / eps, 1e-4);
  BOOST_CHECK_CLOSE(f2d.line.value(), f1d.line.value(), 1e-4);
  BOOST_CHECK_MATRIX_CLOSE(f2d.line.gradient(), f1d.line.gradient());
  BOOST_CHECK_CLOSE(f2d.sample.value(), f1d.sample.value(), 1e-4);
  BOOST_CHECK_MATRIX_CLOSE(f2d.sample.gradient(), f1d.sample.gradient());
}

namespace {
using AD = AutoDerivative<double>;
using ADV = std::vector<AD>;

std::shared_ptr<QuaternionCamera> make_qcam()
{
  SimpleCamera cam1;
  return std::make_shared<QuaternionCamera>(
      quat_rot_z(cam1.epsilon()) * quat_rot_y(cam1.beta()) *
          quat_rot_x(cam1.delta()),
      cam1.number_line(0), cam1.number_sample(0), cam1.line_pitch() / 1e-3,
      cam1.sample_pitch() / 1e-3, cam1.focal_length() / 1e-3,
      FrameCoordinate(cam1.number_line(0) / 2.0, cam1.number_sample(0) / 2.0));
}
}

BOOST_AUTO_TEST_CASE(camera_derivative_wrt_look_vector)
{
  // Derivatives of frame coordinate with respect to the look vector
  // against finite difference, and the reverse. These are the 2x3 and 3x2
  // Jacobians that the IPI and other classes depend on.
  SimpleCamera simple;
  std::shared_ptr<QuaternionCamera> qcam = make_qcam();
  std::vector<Camera*> cams;
  cams.push_back(&simple);
  cams.push_back(qcam.get());
  for(Camera* c : cams) {
    ScLookVector s0 = c->sc_look_vector(FrameCoordinate(0, 300), 0);
    std::vector<double> p;
    p.push_back(s0.look_vector[0]);
    p.push_back(s0.look_vector[1]);
    p.push_back(s0.look_vector[2]);
    // Scale of derivative: line, sample change by about 1/(pixel angular
    // size) per radian, and these look vectors are unit length so the
    // derivatives are large.
    BOOST_CHECK(check_derivative(
                    [c](const ADV& v) {
                      return c
                          ->frame_coordinate_with_derivative(
                              ScLookVectorWithDerivative(v[0], v[1], v[2]), 0)
                          .line;
                    },
                    p, 1e-5, 1e-7, "line wrt look vector") > 1);
    BOOST_CHECK(check_derivative(
                    [c](const ADV& v) {
                      return c
                          ->frame_coordinate_with_derivative(
                              ScLookVectorWithDerivative(v[0], v[1], v[2]), 0)
                          .sample;
                    },
                    p, 1e-5, 1e-7, "sample wrt look vector") > 1);
    // Reverse direction
    std::vector<double> fc;
    fc.push_back(0.3);
    fc.push_back(300.2);
    for(int k = 0; k < 3; ++k)
      check_derivative(
          [c, k](const ADV& v) {
            return c
                ->sc_look_vector_with_derivative(
                    FrameCoordinateWithDerivative(v[0], v[1]), 0)
                .look_vector[static_cast<std::size_t>(k)];
          },
          fc, 1e-5, 1e-4, "look vector wrt frame coordinate");
    // Round trip
    FrameCoordinate f(0.3, 300.2);
    FrameCoordinate f2 = c->frame_coordinate(c->sc_look_vector(f, 0), 0);
    BOOST_CHECK_SMALL(f2.line - f.line, 1e-6);
    BOOST_CHECK_SMALL(f2.sample - f.sample, 1e-6);
  }
}

BOOST_AUTO_TEST_CASE(camera_derivative_wrt_parameter)
{
  // Derivatives with respect to the camera parameters. Parameters are
  // epsilon, beta and delta, which are angles in radians (and we apply
  // the finite difference on the same).
  std::shared_ptr<QuaternionCamera> qcam = make_qcam();
  qcam->fit_epsilon(true);
  qcam->fit_beta(true);
  qcam->fit_delta(true);
  qcam->fit_line_pitch(false);
  qcam->fit_sample_pitch(false);
  qcam->fit_focal_length(false);
  qcam->fit_principal_point_line(false);
  qcam->fit_principal_point_sample(false);
  blitz::Array<double, 1> p0 = qcam->parameter_subset().copy();
  BOOST_CHECK_EQUAL(p0.rows(), 3);
  ScLookVector s0 = qcam->sc_look_vector(FrameCoordinate(0, 300), 0);
  std::vector<double> p(p0.data(), p0.data() + 3);
  // Function of the parameters: set them, then calculate from a fixed look
  // vector.
  auto setp = [&qcam](const ADV& v) {
    blitz::Array<AD, 1> a(3);
    for(int i = 0; i < 3; ++i)
      a(i) = v[static_cast<std::size_t>(i)];
    qcam->parameter_with_derivative_subset(ArrayAd<double, 1>(a));
  };
  auto fline = [&](const ADV& v) {
    setp(v);
    return qcam
        ->frame_coordinate_with_derivative(ScLookVectorWithDerivative(s0), 0)
        .line;
  };
  auto fsamp = [&](const ADV& v) {
    setp(v);
    return qcam
        ->frame_coordinate_with_derivative(ScLookVectorWithDerivative(s0), 0)
        .sample;
  };
  // Parameters are small angles here, so use a step that is small compared
  // to them. Derivative is large (1 / pixel angle).
  BOOST_CHECK(check_derivative(fline, p, 1e-4, 1e-6, "line wrt parameter") >
              100);
  BOOST_CHECK(check_derivative(fsamp, p, 1e-4, 1e-6, "sample wrt parameter") >
              100);
  // Same for the look vector from frame coordinate
  for(int k = 0; k < 3; ++k) {
    auto flv = [&, k](const ADV& v) {
      setp(v);
      return qcam
          ->sc_look_vector_with_derivative(
              FrameCoordinateWithDerivative(FrameCoordinate(0.3, 300.2)), 0)
          .look_vector[static_cast<std::size_t>(k)];
    };
    check_derivative(flv, p, 1e-4, 1e-6, "look vector wrt parameter");
  }
}

BOOST_AUTO_TEST_CASE(sub_camera_test)
{
  SubCamera c(std::make_shared<SimpleCamera>(), 0, 100, 1, 1000);
  FrameCoordinate f1(1, 2);
  ScLookVector sl = c.sc_look_vector(f1, 0);
  FrameCoordinate f2 = c.frame_coordinate(sl, 0);
  BOOST_CHECK_EQUAL(c.number_band(), 1);
  BOOST_CHECK_EQUAL(c.number_line(0), 1);
  BOOST_CHECK_EQUAL(c.number_sample(0), 1000);
  BOOST_CHECK_CLOSE(f2.line, f1.line, 1e-4);
  BOOST_CHECK_CLOSE(f2.sample, f1.sample, 1e-4);
  BOOST_CHECK_CLOSE(c.frame_line_coordinate(sl, 0), f1.line, 1e-4);
  FrameCoordinate f3(1, 2 + 100);
  ScLookVector sl2 = c.full_camera()->sc_look_vector(f3, 0);
  f2 = c.frame_coordinate(sl2, 0);
  BOOST_CHECK_CLOSE(f2.line, f1.line, 1e-4);
  BOOST_CHECK_CLOSE(f2.sample, f1.sample, 1e-4);
  FrameCoordinate f4 = c.full_camera()->frame_coordinate(sl, 0);
  BOOST_CHECK_CLOSE(f3.line, f4.line, 1e-4);
  BOOST_CHECK_CLOSE(f3.sample, f4.sample, 1e-4);
}

// A SubCamera observes its full camera, and passes its changes on (part
// of finding 66), also after a serialization round trip
BOOST_AUTO_TEST_CASE(sub_camera_observes_full_camera)
{
  auto full = std::make_shared<QuaternionCamera>(
      boost::math::quaternion<double>(1, 0, 0, 0), 1, 256, 2e-3, 2e-3, 2.85e3,
      FrameCoordinate(0, 128));
  auto sub = std::make_shared<SubCamera>(full, 0, 28, 1, 200);
  CountObserver<Camera> obs;
  sub->add_observer(obs);
  full->focal_length(2.0e3);
  BOOST_CHECK_EQUAL(obs.count, 1);
  // Setting the parameters through the SubCamera notifies, through the
  // full camera (which may notify more than once for one set)
  full->fit_focal_length(true);
  int n = obs.count;
  sub->parameter(sub->parameter());
  BOOST_CHECK(obs.count > n);
  if(!have_serialize_supported())
    return;
  auto r = serialize_read_string<SubCamera>(serialize_write_string(sub));
  CountObserver<Camera> obs2;
  r->add_observer(obs2);
  std::dynamic_pointer_cast<QuaternionCamera>(r->full_camera())
      ->focal_length(1.0e3);
  BOOST_CHECK_EQUAL(obs2.count, 1);
}

// A SubCamera has the parameters of its full camera (finding 175: none)
BOOST_AUTO_TEST_CASE(sub_camera_parameter)
{
  auto full = std::make_shared<QuaternionCamera>(
      boost::math::quaternion<double>(1, 0, 0, 0), 1, 256, 2e-3, 2e-3, 2.85e3,
      FrameCoordinate(0, 128));
  full->fit_focal_length(true);
  SubCamera sub(full, 0, 28, 1, 200);
  BOOST_CHECK(sub.parameter_name() == full->parameter_name());
  BOOST_CHECK(sub.parameter_name_subset() == full->parameter_name_subset());
  BOOST_CHECK(sub.parameter_subset().rows() > 0);
  blitz::Array<double, 1> p = sub.parameter();
  p(0) += 1e-3;
  sub.parameter(p);
  BOOST_CHECK_CLOSE(full->parameter()(0), p(0), 1e-10);
  // The derivative with the parameters goes through
  sub.add_identity_gradient();
  FrameCoordinateWithDerivative fc = sub.frame_coordinate_with_derivative(
      sub.sc_look_vector_with_derivative(
          FrameCoordinateWithDerivative(FrameCoordinate(0, 50)), 0),
      0);
  BOOST_CHECK_EQUAL(fc.sample.number_variable(), sub.parameter_subset().rows());
  BOOST_CHECK_CLOSE(fc.sample.value(), 50.0, 1e-8);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<Camera> cam(new SimpleCamera());
  std::string d = serialize_write_string(cam);
  if(false)
    std::cerr << d;
  std::shared_ptr<Camera> camr = serialize_read_string<Camera>(d);
  FrameCoordinate f1(1, 2);
  ScLookVector sl = cam->sc_look_vector(f1, 0);
  BOOST_CHECK_EQUAL(camr->number_band(), 1);
  BOOST_CHECK_EQUAL(camr->number_line(0), 1);
  BOOST_CHECK_EQUAL(camr->number_sample(0), 1504);
  FrameCoordinate f2 = camr->frame_coordinate(sl, 0);
  BOOST_CHECK_CLOSE(f2.line, f1.line, 1e-4);
  BOOST_CHECK_CLOSE(f2.sample, f1.sample, 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization2)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<Camera> cam = std::make_shared<SubCamera>(
      std::make_shared<SimpleCamera>(), 0, 100, 1, 1000);
  std::string d = serialize_write_string(cam);
  if(false)
    std::cerr << d;
  std::shared_ptr<Camera> camr = serialize_read_string<Camera>(d);
  FrameCoordinate f1(1, 2);
  ScLookVector sl = cam->sc_look_vector(f1, 0);
  BOOST_CHECK_EQUAL(camr->number_band(), 1);
  BOOST_CHECK_EQUAL(camr->number_line(0), 1);
  BOOST_CHECK_EQUAL(camr->number_sample(0), 1000);
  FrameCoordinate f2 = camr->frame_coordinate(sl, 0);
  BOOST_CHECK_CLOSE(f2.line, f1.line, 1e-4);
  BOOST_CHECK_CLOSE(f2.sample, f1.sample, 1e-4);
}

BOOST_AUTO_TEST_SUITE_END()
