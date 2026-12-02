#include "unit_test_support.h"
#include "camera_radial_distortion_and_transform.h"
#include "constant.h"
#include <sstream>

using namespace GeoCal;

class CameraRadialDistortionAndTransformFixture : public GlobalFixture {
public:
  CameraRadialDistortionAndTransformFixture()
  {
    k.resize(3);
    k = 1e-4, 1e-8, 0.0;
    ccd_off.resize(2);
    ccd_off = 100, 200;
    ccd_cen.resize(2);
    ccd_cen = 10, 20;
    t_off.resize(2);
    t_off = 1.5, -2.5;
    t_m.resize(2, 2);
    // Maps (ccd_sample, ccd_line) to focal plane (x, y) in mm
    t_m = 0.01, 0.002, -0.003, 0.01;
    // Inverse of t_m, and tinv_off such that tinv(t(p)) = p.
    double det = t_m(0, 0) * t_m(1, 1) - t_m(0, 1) * t_m(1, 0);
    tinv_m.resize(2, 2);
    tinv_m = t_m(1, 1) / det, -t_m(0, 1) / det, -t_m(1, 0) / det,
    t_m(0, 0) / det;
    tinv_off.resize(2);
    tinv_off(0) = -(tinv_m(0, 0) * t_off(0) + tinv_m(0, 1) * t_off(1));
    tinv_off(1) = -(tinv_m(1, 0) * t_off(0) + tinv_m(1, 1) * t_off(1));
  }
  std::shared_ptr<CameraRadialDistortionAndTransform> camera(int bin) const
  {
    return std::make_shared<CameraRadialDistortionAndTransform>(
        boost::math::quaternion<double>(1, 0, 0, 0), k, 1000, 2000, 0.01, 0.01,
        100.0, bin, ccd_off, ccd_cen, t_off, t_m, tinv_off, tinv_m);
  }
  blitz::Array<double, 1> k, ccd_off, ccd_cen, t_off, tinv_off;
  blitz::Array<double, 2> t_m, tinv_m;
};

BOOST_FIXTURE_TEST_SUITE(camera_radial_distortion_and_transform,
                         CameraRadialDistortionAndTransformFixture)

BOOST_AUTO_TEST_CASE(hand_calculation)
{
  // Binning of 1. Frame coordinate -> ccd line, sample:
  //   ccd_line = line + ccd_off(1) - ccd_cen(1) - (bin / 2 - 0.5)
  //   ccd_sample = sample * bin + ccd_off(0) - ccd_cen(0)
  std::shared_ptr<CameraRadialDistortionAndTransform> cam = camera(1);
  FrameCoordinate fc(50.0, 80.0);
  double ccd_line = 50.0 + 200 - 20 - 0.0;
  double ccd_sample = 80.0 + 100 - 10;
  double xfp, yfp;
  cam->fc_to_focal_plane(fc, 0, xfp, yfp);
  BOOST_CHECK_CLOSE(xfp, 1.5 + 0.01 * ccd_sample + 0.002 * ccd_line, 1e-10);
  BOOST_CHECK_CLOSE(yfp, -2.5 - 0.003 * ccd_sample + 0.01 * ccd_line, 1e-10);
  FrameCoordinate fcr = cam->focal_plane_to_fc(0, xfp, yfp);
  BOOST_CHECK_SMALL(fcr.line - fc.line, 1e-8);
  BOOST_CHECK_SMALL(fcr.sample - fc.sample, 1e-8);
  // Bin mode 2, (bin / 2 - 0.5) is 0.5, and sample is multiplied by 2
  std::shared_ptr<CameraRadialDistortionAndTransform> cam2 = camera(2);
  double ccd_line2 = 50.0 + 200 - 20 - 0.5;
  double ccd_sample2 = 80.0 * 2 + 100 - 10;
  cam2->fc_to_focal_plane(fc, 0, xfp, yfp);
  BOOST_CHECK_CLOSE(xfp, 1.5 + 0.01 * ccd_sample2 + 0.002 * ccd_line2, 1e-10);
  BOOST_CHECK_CLOSE(yfp, -2.5 - 0.003 * ccd_sample2 + 0.01 * ccd_line2, 1e-10);
  fcr = cam2->focal_plane_to_fc(0, xfp, yfp);
  BOOST_CHECK_SMALL(fcr.line - fc.line, 1e-8);
  BOOST_CHECK_SMALL(fcr.sample - fc.sample, 1e-8);
}

BOOST_AUTO_TEST_CASE(round_trips)
{
  for(int bin : {1, 2, 4}) {
    std::shared_ptr<CameraRadialDistortionAndTransform> cam = camera(bin);
    for(double line : {0.0, 10.0, 500.0, 999.0})
      for(double samp : {0.0, 33.0, 1000.0, 1999.0}) {
        FrameCoordinate fc(line, samp);
        // Through the focal plane
        double xfp, yfp;
        cam->fc_to_focal_plane(fc, 0, xfp, yfp);
        FrameCoordinate fcr = cam->focal_plane_to_fc(0, xfp, yfp);
        BOOST_CHECK_SMALL(fcr.line - line, 1e-7);
        BOOST_CHECK_SMALL(fcr.sample - samp, 1e-7);
        // With derivative
        AutoDerivative<double> xd, yd;
        cam->fc_to_focal_plane(FrameCoordinateWithDerivative(line, samp), 0, xd,
                               yd);
        BOOST_CHECK_CLOSE(xd.value(), xfp, 1e-8);
        BOOST_CHECK_CLOSE(yd.value(), yfp, 1e-8);
        FrameCoordinateWithDerivative fcd = cam->focal_plane_to_fc(0, xd, yd);
        BOOST_CHECK_SMALL(fcd.line.value() - line, 1e-7);
        BOOST_CHECK_SMALL(fcd.sample.value() - samp, 1e-7);
        // Through a look vector, including radial distortion
        ScLookVector slv = cam->sc_look_vector(fc, 0);
        FrameCoordinate fcl = cam->frame_coordinate(slv, 0);
        BOOST_CHECK_SMALL(fcl.line - line, 1e-3);
        BOOST_CHECK_SMALL(fcl.sample - samp, 1e-3);
      }
  }
  std::shared_ptr<CameraRadialDistortionAndTransform> cam = camera(1);
  BOOST_CHECK_THROW(cam->focal_plane_to_fc(1, 0.0, 0.0), Exception);
  double x, y;
  BOOST_CHECK_THROW(cam->fc_to_focal_plane(FrameCoordinate(0, 0), 1, x, y),
                    Exception);
  AutoDerivative<double> xd, yd;
  BOOST_CHECK_THROW(
      cam->fc_to_focal_plane(FrameCoordinateWithDerivative(0, 0), 1, xd, yd),
      Exception);
  BOOST_CHECK_THROW(cam->focal_plane_to_fc(1, xd, yd), Exception);
}

BOOST_AUTO_TEST_CASE(accessors_and_print)
{
  std::shared_ptr<CameraRadialDistortionAndTransform> cam = camera(2);
  BOOST_CHECK_EQUAL(cam->bin_mode(), 2);
  cam->bin_mode(4);
  BOOST_CHECK_EQUAL(cam->bin_mode(), 4);
  BOOST_CHECK_MATRIX_CLOSE_TOL(cam->ccd_off(), ccd_off, 1e-12);
  BOOST_CHECK_MATRIX_CLOSE_TOL(cam->ccd_cen(), ccd_cen, 1e-12);
  BOOST_CHECK_MATRIX_CLOSE_TOL(cam->t_off(), t_off, 1e-12);
  BOOST_CHECK_MATRIX_CLOSE_TOL(cam->t_m(), t_m, 1e-12);
  BOOST_CHECK_MATRIX_CLOSE_TOL(cam->tinv_off(), tinv_off, 1e-12);
  BOOST_CHECK_MATRIX_CLOSE_TOL(cam->tinv_m(), tinv_m, 1e-12);
  blitz::Array<double, 1> v1(2);
  v1 = 7, 8;
  blitz::Array<double, 2> v2(2, 2);
  v2 = 1, 2, 3, 4;
  cam->ccd_off(v1);
  cam->ccd_cen(v1);
  cam->t_off(v1);
  cam->tinv_off(v1);
  cam->t_m(v2);
  cam->tinv_m(v2);
  BOOST_CHECK_MATRIX_CLOSE_TOL(cam->ccd_off(), v1, 1e-12);
  BOOST_CHECK_MATRIX_CLOSE_TOL(cam->ccd_cen(), v1, 1e-12);
  BOOST_CHECK_MATRIX_CLOSE_TOL(cam->t_off(), v1, 1e-12);
  BOOST_CHECK_MATRIX_CLOSE_TOL(cam->tinv_off(), v1, 1e-12);
  BOOST_CHECK_MATRIX_CLOSE_TOL(cam->t_m(), v2, 1e-12);
  BOOST_CHECK_MATRIX_CLOSE_TOL(cam->tinv_m(), v2, 1e-12);
  std::ostringstream os;
  os << *camera(2);
  BOOST_CHECK(os.str().contains("CameraRadialDistortionAndTransform"));
  BOOST_CHECK(os.str().contains("Bin mode:         2"));
  BOOST_CHECK(os.str().contains("Tinv_m"));
}

BOOST_AUTO_TEST_CASE(arrays_are_copied)
{
  // P16 S38: ccd_off and ccd_cen shared the caller's array, so changing it
  // changed the camera
  std::shared_ptr<CameraRadialDistortionAndTransform> cam = camera(1);
  FrameCoordinate fc = cam->frame_coordinate(
      cam->sc_look_vector(FrameCoordinate(300, 700), 0), 0);
  ccd_off = -5, -7;
  ccd_cen = 1, 2;
  BOOST_CHECK_CLOSE(cam->ccd_off()(0), 100.0, 1e-12);
  BOOST_CHECK_CLOSE(cam->ccd_cen()(1), 20.0, 1e-12);
  FrameCoordinate fc2 = cam->frame_coordinate(
      cam->sc_look_vector(FrameCoordinate(300, 700), 0), 0);
  BOOST_CHECK_CLOSE(fc2.line, fc.line, 1e-10);
  BOOST_CHECK_CLOSE(fc2.sample, fc.sample, 1e-10);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<CameraRadialDistortionAndTransform> cam = camera(2);
  std::string d = serialize_write_string(cam);
  std::shared_ptr<CameraRadialDistortionAndTransform> camr =
      serialize_read_string<CameraRadialDistortionAndTransform>(d);
  BOOST_CHECK_EQUAL(camr->bin_mode(), 2);
  BOOST_CHECK_MATRIX_CLOSE_TOL(camr->t_m(), t_m, 1e-12);
  BOOST_CHECK_MATRIX_CLOSE_TOL(camr->tinv_m(), tinv_m, 1e-12);
  BOOST_CHECK_MATRIX_CLOSE_TOL(camr->ccd_off(), ccd_off, 1e-12);
  FrameCoordinate fc(123.0, 456.0);
  ScLookVector s1 = cam->sc_look_vector(fc, 0);
  ScLookVector s2 = camr->sc_look_vector(fc, 0);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(s1.look_vector[i] - s2.look_vector[i], 1e-10);
}

BOOST_AUTO_TEST_CASE(array_shapes)
{
  // Bug hunt finding 56: the six arrays weren't checked, and arrays of
  // one element read past their end.
  blitz::Array<double, 1> one(1);
  one = 0;
  blitz::Array<double, 2> m1(1, 1);
  m1 = 0;
  boost::math::quaternion<double> q(1, 0, 0, 0);
  auto mk = [&](const blitz::Array<double, 1>& Off,
                const blitz::Array<double, 2>& M, int Bin) {
    return CameraRadialDistortionAndTransform(q, k, 1000, 2000, 0.01, 0.01,
                                              100.0, Bin, Off, ccd_cen, t_off,
                                              M, tinv_off, tinv_m);
  };
  BOOST_CHECK_NO_THROW(mk(ccd_off, t_m, 1));
  BOOST_CHECK_THROW(mk(one, t_m, 1), Exception);
  BOOST_CHECK_THROW(mk(ccd_off, m1, 1), Exception);
  BOOST_CHECK_THROW(mk(ccd_off, t_m, 0), Exception);
  BOOST_CHECK_THROW(CameraRadialDistortionAndTransform(
                        q, k, 1000, 2000, 0.01, 0.01, 100.0, 1, ccd_off,
                        ccd_cen, t_off, t_m, one, tinv_m),
                    Exception);
  BOOST_CHECK_THROW(camera(1)->bin_mode(0), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
