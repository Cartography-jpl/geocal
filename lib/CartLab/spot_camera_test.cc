#include "unit_test_support.h"
#include "spot_camera.h"
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(spot_camera, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  std::vector<double> psi_x(3), psi_y(3);
  psi_x[0] = -0.0095544910301;
  psi_x[1] = -0.0095545017004;
  psi_x[2] = -0.0095545133715;
  psi_y[0] = 0.067955961852;
  psi_y[1] = 0.067967964881;
  psi_y[2] = 0.067979966909;
  SpotCamera c(psi_x, psi_y);
  FrameCoordinate f1(1, 1.5);
  ScLookVector sl = c.sc_look_vector(f1, 0);
  FrameCoordinate f2 = c.frame_coordinate(sl, 0);
  BOOST_CHECK_EQUAL(c.number_band(), 1);
  BOOST_CHECK_EQUAL(c.number_line(0), 1);
  BOOST_CHECK_EQUAL(c.number_sample(0), 3);
  BOOST_CHECK_CLOSE(f2.line, f1.line, 1e-4);
  BOOST_CHECK_CLOSE(f2.sample, f1.sample, 1e-4);
  f1.line = -1;
  f1.sample = -1;
  sl = c.sc_look_vector(f1, 0);
  f2 = c.frame_coordinate(sl, 0);
  BOOST_CHECK_CLOSE(f2.line, f1.line, 1e-4);
  BOOST_CHECK_CLOSE(f2.sample, f1.sample, 1e-4);
  f1.sample = 4;
  sl = c.sc_look_vector(f1, 0);
  f2 = c.frame_coordinate(sl, 0);
  BOOST_CHECK_CLOSE(f2.line, f1.line, 1e-4);
  BOOST_CHECK_CLOSE(f2.sample, f1.sample, 1e-4);

  sl = c.sc_look_vector(FrameCoordinate(1, 1.5), 0);
  FrameCoordinateWithDerivative f1d(AutoDerivative<double>(1, 0, 2),
                                    AutoDerivative<double>(1.5, 1, 2));
  ScLookVectorWithDerivative sld = c.sc_look_vector_with_derivative(f1d, 0);
  FrameCoordinateWithDerivative f2d =
      c.frame_coordinate_with_derivative(sld, 0);
  BOOST_CHECK_CLOSE(sld.look_vector[0].value(), sl.look_vector[0], 1e-4);
  BOOST_CHECK_CLOSE(sld.look_vector[1].value(), sl.look_vector[1], 1e-4);
  BOOST_CHECK_CLOSE(sld.look_vector[2].value(), sl.look_vector[2], 1e-4);
  BOOST_CHECK_CLOSE(f2d.line.value(), f1d.line.value(), 1e-4);
  BOOST_CHECK_MATRIX_CLOSE(f2d.line.gradient(), f1d.line.gradient());
  BOOST_CHECK_CLOSE(f2d.sample.value(), f1d.sample.value(), 1e-4);
  BOOST_CHECK_MATRIX_CLOSE(f2d.sample.gradient(), f1d.sample.gradient());
  double eps = 0.01;
  ScLookVector slv2 = c.sc_look_vector(FrameCoordinate(1 + eps, 1.5), 0);
  BOOST_CHECK_CLOSE(sld.look_vector[0].gradient()(0),
                    (slv2.look_vector[0] - sl.look_vector[0]) / eps, 1e-4);
  BOOST_CHECK_CLOSE(sld.look_vector[1].gradient()(0),
                    (slv2.look_vector[1] - sl.look_vector[1]) / eps, 1e-4);
  BOOST_CHECK_CLOSE(sld.look_vector[2].gradient()(0),
                    (slv2.look_vector[2] - sl.look_vector[2]) / eps, 1e-4);
  slv2 = c.sc_look_vector(FrameCoordinate(1, 1.5 + eps), 0);
  BOOST_CHECK_CLOSE(sld.look_vector[0].gradient()(1),
                    (slv2.look_vector[0] - sl.look_vector[0]) / eps, 1e-4);
  BOOST_CHECK_CLOSE(sld.look_vector[1].gradient()(1),
                    (slv2.look_vector[1] - sl.look_vector[1]) / eps, 1e-4);
  BOOST_CHECK_CLOSE(sld.look_vector[2].gradient()(1),
                    (slv2.look_vector[2] - sl.look_vector[2]) / eps, 1e-4);
}

BOOST_AUTO_TEST_CASE(extrapolation_derivative_and_errors)
{
  std::vector<double> psi_x(3), psi_y(3);
  psi_x[0] = -0.0095544910301;
  psi_x[1] = -0.0095545017004;
  psi_x[2] = -0.0095545133715;
  psi_y[0] = 0.067955961852;
  psi_y[1] = 0.067967964881;
  psi_y[2] = 0.067979966909;
  SpotCamera c(psi_x, psi_y);
  // Round trip inside the detector and extrapolated on both sides. The
  // look direction for sample is the interpolated psi.
  for(double smp : {-5.5, -0.25, 0.0, 0.75, 1.0, 1.9, 2.0, 7.25}) {
    FrameCoordinate f1(0.5, smp);
    ScLookVector sl = c.sc_look_vector(f1, 0);
    FrameCoordinate f2 = c.frame_coordinate(sl, 0);
    BOOST_CHECK_SMALL(f2.line - f1.line, 1e-5);
    BOOST_CHECK_SMALL(f2.sample - f1.sample, 1e-5);
    // The version with derivative gives the same value
    FrameCoordinateWithDerivative fd(AutoDerivative<double>(0.5, 0, 2),
                                     AutoDerivative<double>(smp, 1, 2));
    ScLookVectorWithDerivative sld = c.sc_look_vector_with_derivative(fd, 0);
    for(int i = 0; i < 3; ++i)
      BOOST_CHECK_CLOSE(sld.look_vector[i].value(), sl.look_vector[i], 1e-8);
    FrameCoordinateWithDerivative fd2 =
        c.frame_coordinate_with_derivative(sld, 0);
    BOOST_CHECK_SMALL(fd2.line.value() - f1.line, 1e-5);
    BOOST_CHECK_SMALL(fd2.sample.value() - f1.sample, 1e-5);
    // Sample is its own variable, so d sample / d sample = 1
    BOOST_CHECK_CLOSE(fd2.sample.gradient()(1), 1.0, 1e-3);
  }
  // Look vector angle for exact sample 1 is psi_y[1] by definition
  ScLookVector sl1 = c.sc_look_vector(FrameCoordinate(0, 1), 0);
  BOOST_CHECK_CLOSE(atan(sl1.look_vector[0] / sl1.look_vector[2]) * -1,
                    -psi_y[1], 1e-6);
  BOOST_CHECK_THROW(c.sc_look_vector(FrameCoordinate(0, 1), 1), Exception);
  std::ostringstream os;
  os << c;
  BOOST_CHECK(os.str().find("Spot Camera") != std::string::npos);
  BOOST_CHECK(os.str().find("Number sample: 3") != std::string::npos);
  // Bad constructor arguments
  std::vector<double> one(1, 0.1);
  BOOST_CHECK_THROW(SpotCamera(one, one), Exception);
  std::vector<double> psi_y2(2, 0.1);
  BOOST_CHECK_THROW(SpotCamera(psi_x, psi_y2), Exception);
  std::vector<double> decreasing = psi_y;
  decreasing[1] = psi_y[0] - 0.001;
  BOOST_CHECK_THROW(SpotCamera(psi_x, decreasing), Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;

  std::vector<double> psi_x(3), psi_y(3);
  psi_x[0] = -0.0095544910301;
  psi_x[1] = -0.0095545017004;
  psi_x[2] = -0.0095545133715;
  psi_y[0] = 0.067955961852;
  psi_y[1] = 0.067967964881;
  psi_y[2] = 0.067979966909;
  boost::shared_ptr<Camera> cam(new SpotCamera(psi_x, psi_y));
  FrameCoordinate f1(1, 1.5);
  ScLookVector sl = cam->sc_look_vector(f1, 0);
  std::string d = serialize_write_string(cam);
  if(false)
    std::cerr << d;
  boost::shared_ptr<SpotCamera> camr = serialize_read_string<SpotCamera>(d);

  BOOST_CHECK_EQUAL(camr->number_band(), 1);
  BOOST_CHECK_EQUAL(camr->number_line(0), 1);
  BOOST_CHECK_EQUAL(camr->number_sample(0), 3);
  FrameCoordinate f2 = camr->frame_coordinate(sl, 0);
  BOOST_CHECK_CLOSE(f2.line, f1.line, 1e-4);
  BOOST_CHECK_CLOSE(f2.sample, f1.sample, 1e-4);
}

BOOST_AUTO_TEST_SUITE_END()
