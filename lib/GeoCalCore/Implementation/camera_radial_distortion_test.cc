#include "unit_test_support.h"
#include <atomic>
#include <thread>
#include <vector>
#include "camera_radial_distortion.h"
#include "constant.h"
#include <iostream>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(camera_radial_distortion, GlobalFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  // This is MRO CTX camera, just as a reasonable camera to use.
  blitz::Array<double, 1> k_radial(3);
  k_radial = -0.00734339259200545000000, 0.00002837587863624170000,
  0.00000001284198912402710;
  // SPICE OD_K uses opposite sign convention
  k_radial *= -1;
  double focal_length = 352.9271664;
  double pitch = 7e-3;
  int left_masked = 38;
  CameraRadialDistortion cam(
      boost::math::quaternion<double>(1, 0, 0, 0), k_radial, 1, 5000, pitch,
      pitch, focal_length,
      FrameCoordinate(0.430442527 - 0.5, 2543.46099 - 0.5 + left_masked));
  QuaternionCamera cam_no_distort(
      boost::math::quaternion<double>(1, 0, 0, 0), 1, 5000, pitch, pitch,
      focal_length,
      FrameCoordinate(0.430442527 - 0.5, 2543.46099 - 0.5 + left_masked));
  // Location of undistorted pixel (0,0) in distorted camera
  //std::cerr << cam.frame_coordinate(cam_no_distort.sc_look_vector(FrameCoordinate(0,0),0),0) << "\n";
  // Location of undistorted pixel (0,5000) in distorted camera
  //std::cerr << cam.frame_coordinate(cam_no_distort.sc_look_vector(FrameCoordinate(0,5000),0),0) << "\n";
  ScLookVector slv = cam.sc_look_vector(FrameCoordinate(0.5, 1), 0);
  ScLookVector slv2 = cam.sc_look_vector(FrameCoordinate(0.5, 5000), 0);
  FrameCoordinate fc = cam.frame_coordinate(slv, 0);
  FrameCoordinate fc2 = cam.frame_coordinate(slv2, 0);
  BOOST_CHECK_CLOSE(fc.line, 0.5, 1e-2);
  BOOST_CHECK(fabs(fc.sample - 1.0) < 0.01);
  BOOST_CHECK_CLOSE(fc2.line, 0.5, 1e-2);
  BOOST_CHECK_CLOSE(fc2.sample, 5000.0, 1e-2);
}

BOOST_AUTO_TEST_CASE(derivative)
{
  // The derivatives include the distortion's own dependence on the
  // position (finding 36: it was held constant, 2% off at the edge).
  // A camera with a large distortion, as the CTX one above but 20 times
  // stronger, so a dropped term shows.
  blitz::Array<double, 1> k_radial(3);
  k_radial = 0.00734339259200545, -0.0000283758786362417,
  -0.0000000128419891240271;
  k_radial *= 20;
  double pitch = 7e-3;
  CameraRadialDistortion cam(boost::math::quaternion<double>(1, 0, 0, 0),
                             k_radial, 1, 5000, pitch, pitch, 352.9271664,
                             FrameCoordinate(0, 2500));
  using AD = AutoDerivative<double>;
  for(double smp : {10.0, 1000.0, 4000.0}) {
    FrameCoordinateWithDerivative fcd(AD(0.3, 0, 2), AD(smp, 1, 2));
    ScLookVectorWithDerivative slv = cam.sc_look_vector_with_derivative(fcd, 0);
    // Against a central difference of the double form
    double h = 1e-2;
    for(int var = 0; var < 2; ++var) {
      FrameCoordinate fp(0.3 + (var == 0 ? h : 0), smp + (var == 1 ? h : 0));
      FrameCoordinate fm(0.3 - (var == 0 ? h : 0), smp - (var == 1 ? h : 0));
      ScLookVector sp = cam.sc_look_vector(fp, 0);
      ScLookVector sm = cam.sc_look_vector(fm, 0);
      for(std::size_t i = 0; i < 3; ++i) {
        double fd = (sp.look_vector[i] / sp.length() -
                     sm.look_vector[i] / sm.length()) /
                    (2 * h);
        double an = (slv.look_vector[i] / slv.length()).gradient()(var);
        // The derivative is about 2e-5 a pixel, the distortion term 1e-6
        BOOST_CHECK(fabs(an - fd) < 1e-10);
      }
    }
    // And back: frame_coordinate(sc_look_vector(fc)) has the identity as
    // its jacobian
    FrameCoordinateWithDerivative fc2 =
        cam.frame_coordinate_with_derivative(slv, 0);
    BOOST_CHECK(fabs(fc2.line.gradient()(0) - 1) < 1e-6);
    BOOST_CHECK(fabs(fc2.line.gradient()(1)) < 1e-6);
    BOOST_CHECK(fabs(fc2.sample.gradient()(0)) < 1e-6);
    BOOST_CHECK(fabs(fc2.sample.gradient()(1) - 1) < 1e-6);
  }
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  blitz::Array<double, 1> k_radial(3);
  k_radial = -0.00734339259200545000000, 0.00002837587863624170000,
  0.00000001284198912402710;
  double focal_length = 352.9271664;
  double pitch = 7e-3;
  int left_masked = 38;
  std::shared_ptr<Camera> cam = std::make_shared<CameraRadialDistortion>(
      boost::math::quaternion<double>(1, 0, 0, 0), k_radial, 1, 5000, pitch,
      pitch, focal_length,
      FrameCoordinate(0.430442527 - 0.5, 2543.46099 - 0.5 + left_masked));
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

namespace {
// Focal length 100 mm, pitch 0.1 mm, 200 x 200 detector with the principal
// point in the middle. The focal plane edge is then at r = 10 mm.
CameraRadialDistortion make_cam(const blitz::Array<double, 1>& k)
{
  return CameraRadialDistortion(boost::math::quaternion<double>(1, 0, 0, 0), k,
                                200, 200, 0.1, 0.1, 100.0,
                                FrameCoordinate(100, 100));
}
}

BOOST_AUTO_TEST_CASE(hand_calculation)
{
  // dr/r = k0 + r^2 (k1 + r^2 k2). The look vector in the detector coordinate
  // system is (x - x dr/r, y - y dr/r, f) for a focal plane position (x, y)
  // (see class description)
  blitz::Array<double, 1> k(3);
  k = 1e-3, 1e-6, 1e-9;
  CameraRadialDistortion cam = make_cam(k);
  BOOST_CHECK_MATRIX_CLOSE_TOL(cam.k_distort(), k, 1e-15);
  // Pixel 60 lines and 80 samples from the center. LINE_IS_X, so x is 6 mm and
  // y is 8 mm, and r is 10 mm.
  FrameCoordinate fc(160, 180);
  double x = 6, y = 8;
  double r2 = x * x + y * y;
  double drr = 1e-3 + r2 * (1e-6 + r2 * 1e-9);
  ScLookVector slv = cam.sc_look_vector(fc, 0);
  BOOST_CHECK_CLOSE(slv.look_vector[0], x * (1 - drr), 1e-8);
  BOOST_CHECK_CLOSE(slv.look_vector[1], y * (1 - drr), 1e-8);
  BOOST_CHECK_CLOSE(slv.look_vector[2], 100.0, 1e-8);
  // Principal point isn't distorted
  ScLookVector slv0 = cam.sc_look_vector(FrameCoordinate(100, 100), 0);
  BOOST_CHECK_SMALL(slv0.look_vector[0], 1e-10);
  BOOST_CHECK_SMALL(slv0.look_vector[1], 1e-10);
  // Inverse, which goes through the iterative solution
  FrameCoordinate fcr = cam.frame_coordinate(slv, 0);
  BOOST_CHECK_SMALL(fcr.line - fc.line, 1e-3);
  BOOST_CHECK_SMALL(fcr.sample - fc.sample, 1e-3);
}

BOOST_AUTO_TEST_CASE(round_trips_and_orders)
{
  // 3 and 4 term versions. With the extra term 0, they should agree.
  blitz::Array<double, 1> k3(3), k4(4);
  k3 = -2e-4, 3e-7, -1e-10;
  k4 = -2e-4, 3e-7, -1e-10, 0.0;
  CameraRadialDistortion cam3 = make_cam(k3), cam4 = make_cam(k4);
  for(double line : {0.0, 20.0, 100.0, 150.0, 199.0})
    for(double samp : {0.0, 30.0, 100.0, 170.0, 200.0}) {
      FrameCoordinate fc(line, samp);
      ScLookVector s3 = cam3.sc_look_vector(fc, 0);
      ScLookVector s4 = cam4.sc_look_vector(fc, 0);
      for(std::size_t i = 0; i < 3; ++i)
        BOOST_CHECK_SMALL(s3.look_vector[i] - s4.look_vector[i], 1e-10);
      FrameCoordinate r = cam3.frame_coordinate(s3, 0);
      BOOST_CHECK_SMALL(r.line - line, 1e-3);
      BOOST_CHECK_SMALL(r.sample - samp, 1e-3);
      // Derivative versions agree with value versions
      ScLookVectorWithDerivative sd = cam3.sc_look_vector_with_derivative(
          FrameCoordinateWithDerivative(line, samp), 0);
      for(std::size_t i = 0; i < 3; ++i)
        BOOST_CHECK_SMALL(sd.look_vector[i].value() - s3.look_vector[i], 1e-10);
      FrameCoordinateWithDerivative rd =
          cam3.frame_coordinate_with_derivative(sd, 0);
      BOOST_CHECK_SMALL(rd.line.value() - line, 1e-3);
      BOOST_CHECK_SMALL(rd.sample.value() - samp, 1e-3);
    }
  // Fourth term matters at the edge
  k4(3) = 1e-12;
  CameraRadialDistortion cam4b = make_cam(k4);
  ScLookVector sa = cam3.sc_look_vector(FrameCoordinate(199, 200), 0);
  ScLookVector sb = cam4b.sc_look_vector(FrameCoordinate(199, 200), 0);
  // r2 ~ 2e2, r2^3 ~ 8e6, so 1e-12 * 8e6 * 10 mm is about 1e-4 mm
  BOOST_CHECK(fabs(sa.look_vector[0] - sb.look_vector[0]) > 1e-5);
  // No distortion is the same as the QuaternionCamera
  blitz::Array<double, 1> kz(3);
  kz = 0, 0, 0;
  CameraRadialDistortion camz = make_cam(kz);
  QuaternionCamera camq(boost::math::quaternion<double>(1, 0, 0, 0), 200, 200,
                        0.1, 0.1, 100.0, FrameCoordinate(100, 100));
  ScLookVector sz = camz.sc_look_vector(FrameCoordinate(10, 20), 0);
  ScLookVector sq = camq.sc_look_vector(FrameCoordinate(10, 20), 0);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(sz.look_vector[i] - sq.look_vector[i], 1e-10);
}

BOOST_AUTO_TEST_CASE(failure_paths)
{
  blitz::Array<double, 1> k5(5);
  k5 = 0;
  BOOST_CHECK_THROW(make_cam(k5), Exception);
  // An empty k_distort is refused in the constructor (bug hunt finding
  // 160: it was accepted, then every use raised)
  blitz::Array<double, 1> k0;
  BOOST_CHECK_THROW(make_cam(k0), Exception);
  blitz::Array<double, 1> k3(3);
  k3 = 0.001, 0.0, 0.0;
  CameraRadialDistortion cam = make_cam(k3);
  BOOST_CHECK_THROW(cam.sc_look_vector(FrameCoordinate(10, 10), 1), Exception);
  // Constructor with mask
  blitz::Array<bool, 1> mask(8);
  mask = true;
  mask(0) = false;
  CameraRadialDistortion cam_mask(
      boost::math::quaternion<double>(1, 0, 0, 0), k3, 200, 200, 0.1, 0.1,
      100.0, FrameCoordinate(100, 100), QuaternionCamera::LINE_IS_Y,
      QuaternionCamera::INCREASE_IS_NEGATIVE,
      QuaternionCamera::INCREASE_IS_POSITIVE, mask);
  BOOST_CHECK(!cam_mask.fit_epsilon());
  BOOST_CHECK(cam_mask.frame_convention() == QuaternionCamera::LINE_IS_Y);
  BOOST_CHECK(cam_mask.line_direction() ==
              QuaternionCamera::INCREASE_IS_NEGATIVE);
  std::ostringstream os;
  os << cam_mask;
  BOOST_CHECK(os.str().contains("CameraRadialDistortion"));
}

BOOST_AUTO_TEST_CASE(short_k_distort)
{
  // Bug hunt finding 160: 1 or 2 coefficients are the model with the rest
  // 0 (they raised at every use).
  for(int n = 1; n <= 2; ++n) {
    blitz::Array<double, 1> k(n), kpad(3);
    k = 1e-3;
    if(n == 2)
      k(1) = 2e-5;
    kpad = 0;
    kpad(blitz::Range(0, n - 1)) = k;
    CameraRadialDistortion cam = make_cam(k);
    CameraRadialDistortion campad = make_cam(kpad);
    BOOST_CHECK_EQUAL(cam.k_distort().rows(), n);
    FrameCoordinate fc(30.25, 170.75);
    ScLookVector lv = cam.sc_look_vector(fc, 0);
    ScLookVector lvpad = campad.sc_look_vector(fc, 0);
    for(std::size_t i = 0; i < 3; ++i)
      BOOST_CHECK_CLOSE(lv.look_vector[i], lvpad.look_vector[i], 1e-10);
    FrameCoordinate fc2 = cam.frame_coordinate(lv, 0);
    FrameCoordinate fc2pad = campad.frame_coordinate(lv, 0);
    // The inverse is iterative: the same answer as the padded camera, and
    // a round trip to its tolerance
    BOOST_CHECK_SMALL(fc2.line - fc2pad.line, 1e-9);
    BOOST_CHECK_SMALL(fc2.sample - fc2pad.sample, 1e-9);
    BOOST_CHECK_SMALL(fc2.line - fc.line, 1e-4);
    BOOST_CHECK_SMALL(fc2.sample - fc.sample, 1e-4);
    FrameCoordinateWithDerivative fcd =
        cam.frame_coordinate_with_derivative(ScLookVectorWithDerivative(lv), 0);
    BOOST_CHECK_SMALL(fcd.line.value() - fc2pad.line, 1e-9);
  }
}

BOOST_AUTO_TEST_CASE(threads)
{
  // One camera shared by several threads. The distortion limit used to
  // be kept in mutable members, so threads could read each other's half
  // calculated values. Boost.Test isn't thread safe, so the threads
  // count what is wrong and we check here.
  blitz::Array<double, 1> k_radial(3);
  k_radial = 0.00734339259200545, -0.0000283758786362417,
  -0.0000000128419891240271;
  const double pitch = 7e-3;
  const CameraRadialDistortion cam(boost::math::quaternion<double>(1, 0, 0, 0),
                                   k_radial, 1, 5000, pitch, pitch, 352.9271664,
                                   FrameCoordinate(-0.07, 2580.96));
  std::vector<FrameCoordinate> fc_expect;
  const int npoint = 50;
  for(int i = 0; i < npoint; ++i) {
    // Some points well past the edge of the camera, where the limit applies.
    ScLookVector slv =
        cam.sc_look_vector(FrameCoordinate(0.5, i * 150.0 - 1000), 0);
    fc_expect.push_back(cam.frame_coordinate(slv, 0));
  }
  const std::size_t nthread = 8;
  std::atomic<int> nbad{0};
  ThreadErrors errs;
  std::vector<std::thread> workers;
  workers.reserve(nthread);
  for(std::size_t t = 0; t < nthread; ++t)
    workers.emplace_back(errs.wrap([&] {
      for(int rep = 0; rep < 20; ++rep)
        for(int i = 0; i < npoint; ++i) {
          ScLookVector slv =
              cam.sc_look_vector(FrameCoordinate(0.5, i * 150.0 - 1000), 0);
          FrameCoordinate fc = cam.frame_coordinate(slv, 0);
          const FrameCoordinate& e = fc_expect[static_cast<std::size_t>(i)];
          if(fc.line != e.line || fc.sample != e.sample)
            ++nbad;
        }
    }));
  for(auto& w : workers)
    w.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(nbad.load(), 0);
}

BOOST_AUTO_TEST_SUITE_END()
