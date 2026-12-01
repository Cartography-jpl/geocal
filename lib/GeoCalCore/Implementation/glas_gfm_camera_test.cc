#include "unit_test_support.h"
#include "glas_gfm_camera.h"
#include "camera_radial_distortion.h"
#include "quaternion_camera.h"
#include <iostream>
#include <memory>
#include <array>
#include <atomic>
#include <latch>
#include <thread>
#include <vector>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(glas_gfm_camera, GlobalFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  GlasGfmCamera cam;
  // Have two FA pairs, even though they are redundant. This tests the
  // handling of this in the code.
  cam.delta_sample_pair(128);
  blitz::Array<double, 2> fa(2, 4);
  fa = -0.00765, 0, 0, 0, 0, 0, 0.00765, 0;
  cam.field_alignment(fa);
  // GlasGfmCamera should have the same values as this QuaternionCamera.
  QuaternionCamera qcam(boost::math::quaternion<double>(1, 0, 0, 0), 1, 256,
                        0.00765 / 128, 0.00765 / 128, 1.41009182,
                        FrameCoordinate(0, 128), QuaternionCamera::LINE_IS_Y,
                        QuaternionCamera::INCREASE_IS_NEGATIVE,
                        QuaternionCamera::INCREASE_IS_POSITIVE);
  BOOST_CHECK_EQUAL(cam.number_band(), 1);
  BOOST_CHECK_EQUAL(cam.number_line(0), 1);
  BOOST_CHECK_EQUAL(cam.number_sample(0), 256);
  BOOST_CHECK_CLOSE(cam.focal_length(), 1.41009182, 1e-4);
  BOOST_CHECK_EQUAL(cam.sensor_type(), "S");
  if(false) {
    FrameCoordinate fc(-0.5, 0);
    std::cerr << qcam.frame_coordinate(cam.sc_look_vector(fc, 0), 0) << "\n"
              << cam.frame_coordinate(qcam.sc_look_vector(fc, 0), 0) << "\n";
    return;
  }
  for(int i = 0; i < 256; ++i) {
    FrameCoordinate fc1(-0.5, i);
    BOOST_CHECK(fabs(qcam.frame_coordinate(cam.sc_look_vector(fc1, 0), 0).line -
                     fc1.line) < 1e-6);
    BOOST_CHECK(
        fabs(qcam.frame_coordinate(cam.sc_look_vector(fc1, 0), 0).sample -
             fc1.sample) < 1e-6);
    BOOST_CHECK(fabs(cam.frame_coordinate(qcam.sc_look_vector(fc1, 0), 0).line -
                     fc1.line) < 1e-6);
    BOOST_CHECK(
        fabs(cam.frame_coordinate(qcam.sc_look_vector(fc1, 0), 0).sample -
             fc1.sample) < 1e-6);
    FrameCoordinate fc2(0.5, i);
    BOOST_CHECK(fabs(qcam.frame_coordinate(cam.sc_look_vector(fc2, 0), 0).line -
                     fc2.line) < 1e-6);
    BOOST_CHECK(
        fabs(qcam.frame_coordinate(cam.sc_look_vector(fc2, 0), 0).sample -
             fc2.sample) < 1e-6);
    BOOST_CHECK(fabs(cam.frame_coordinate(qcam.sc_look_vector(fc2, 0), 0).line -
                     fc2.line) < 1e-6);
    BOOST_CHECK(
        fabs(cam.frame_coordinate(qcam.sc_look_vector(fc2, 0), 0).sample -
             fc2.sample) < 1e-6);
    FrameCoordinateWithDerivative fc3(-0.5, i);
    BOOST_CHECK(fabs(qcam.frame_coordinate_with_derivative(
                             cam.sc_look_vector_with_derivative(fc3, 0), 0)
                         .line.value() -
                     fc3.line.value()) < 1e-6);
    BOOST_CHECK(fabs(qcam.frame_coordinate_with_derivative(
                             cam.sc_look_vector_with_derivative(fc3, 0), 0)
                         .sample.value() -
                     fc3.sample.value()) < 1e-6);
    BOOST_CHECK(fabs(cam.frame_coordinate_with_derivative(
                            qcam.sc_look_vector_with_derivative(fc3, 0), 0)
                         .line.value() -
                     fc3.line.value()) < 1e-6);
    BOOST_CHECK(fabs(cam.frame_coordinate_with_derivative(
                            qcam.sc_look_vector_with_derivative(fc3, 0), 0)
                         .sample.value() -
                     fc3.sample.value()) < 1e-6);
    FrameCoordinateWithDerivative fc4(0.5, i);
    BOOST_CHECK(fabs(qcam.frame_coordinate_with_derivative(
                             cam.sc_look_vector_with_derivative(fc4, 0), 0)
                         .line.value() -
                     fc4.line.value()) < 1e-6);
    BOOST_CHECK(fabs(qcam.frame_coordinate_with_derivative(
                             cam.sc_look_vector_with_derivative(fc4, 0), 0)
                         .sample.value() -
                     fc4.sample.value()) < 1e-6);
    BOOST_CHECK(fabs(cam.frame_coordinate_with_derivative(
                            qcam.sc_look_vector_with_derivative(fc4, 0), 0)
                         .line.value() -
                     fc4.line.value()) < 1e-6);
    BOOST_CHECK(fabs(cam.frame_coordinate_with_derivative(
                            qcam.sc_look_vector_with_derivative(fc4, 0), 0)
                         .sample.value() -
                     fc4.sample.value()) < 1e-6);
  }

  // Test handling of extended camera for image coordinates outside of
  // the actual camera range.
  FrameCoordinate fext(-5, 128);
  BOOST_CHECK(fabs(qcam.frame_coordinate(cam.sc_look_vector(fext, 0), 0).line -
                   fext.line) < 1e-6);
  BOOST_CHECK(
      fabs(qcam.frame_coordinate(cam.sc_look_vector(fext, 0), 0).sample -
           fext.sample) < 1e-6);
  BOOST_CHECK(fabs(cam.frame_coordinate(qcam.sc_look_vector(fext, 0), 0).line -
                   fext.line) < 1e-6);
  BOOST_CHECK(
      fabs(cam.frame_coordinate(qcam.sc_look_vector(fext, 0), 0).sample -
           fext.sample) < 1e-6);
  fext = FrameCoordinate(5, 128);
  BOOST_CHECK(fabs(qcam.frame_coordinate(cam.sc_look_vector(fext, 0), 0).line -
                   fext.line) < 1e-6);
  BOOST_CHECK(
      fabs(qcam.frame_coordinate(cam.sc_look_vector(fext, 0), 0).sample -
           fext.sample) < 1e-6);
  BOOST_CHECK(fabs(cam.frame_coordinate(qcam.sc_look_vector(fext, 0), 0).line -
                   fext.line) < 1e-6);
  BOOST_CHECK(
      fabs(cam.frame_coordinate(qcam.sc_look_vector(fext, 0), 0).sample -
           fext.sample) < 1e-6);
  fext = FrameCoordinate(0, -10);
  BOOST_CHECK(fabs(qcam.frame_coordinate(cam.sc_look_vector(fext, 0), 0).line -
                   fext.line) < 1e-6);
  BOOST_CHECK(
      fabs(qcam.frame_coordinate(cam.sc_look_vector(fext, 0), 0).sample -
           fext.sample) < 1e-6);
  BOOST_CHECK(fabs(cam.frame_coordinate(qcam.sc_look_vector(fext, 0), 0).line -
                   fext.line) < 1e-6);
  BOOST_CHECK(
      fabs(cam.frame_coordinate(qcam.sc_look_vector(fext, 0), 0).sample -
           fext.sample) < 1e-6);
  fext = FrameCoordinate(0, 256 + 10);
  BOOST_CHECK(fabs(qcam.frame_coordinate(cam.sc_look_vector(fext, 0), 0).line -
                   fext.line) < 1e-6);
  BOOST_CHECK(
      fabs(qcam.frame_coordinate(cam.sc_look_vector(fext, 0), 0).sample -
           fext.sample) < 1e-6);
  BOOST_CHECK(fabs(cam.frame_coordinate(qcam.sc_look_vector(fext, 0), 0).line -
                   fext.line) < 1e-6);
  BOOST_CHECK(
      fabs(cam.frame_coordinate(qcam.sc_look_vector(fext, 0), 0).sample -
           fext.sample) < 1e-6);
}

BOOST_AUTO_TEST_CASE(fractional_delta_sample_pair)
{
  // delta_sample_pair need not be a whole number (it was truncated to an
  // int before, so 2.5 acted as 2, and anything below 1 divided by zero).
  // Same as basic_test, with the two pairs 2.5 samples apart (so 5
  // samples).
  GlasGfmCamera cam(1, 5);
  cam.delta_sample_pair(2.5);
  blitz::Array<double, 2> fa(2, 4);
  fa = -0.00765, 0, 0, 0, 0, 0, 0.00765, 0;
  cam.field_alignment(fa);
  QuaternionCamera qcam(boost::math::quaternion<double>(1, 0, 0, 0), 1, 5,
                        0.00765 / 2.5, 0.00765 / 2.5, 1.41009182,
                        FrameCoordinate(0, 2.5), QuaternionCamera::LINE_IS_Y,
                        QuaternionCamera::INCREASE_IS_NEGATIVE,
                        QuaternionCamera::INCREASE_IS_POSITIVE);
  for(int k = 0; k <= 20; ++k) {
    FrameCoordinate fc1(-0.5, k * 0.25);
    FrameCoordinate fc2 = qcam.frame_coordinate(cam.sc_look_vector(fc1, 0), 0);
    BOOST_CHECK_SMALL(fc2.line - fc1.line, 1e-6);
    BOOST_CHECK_SMALL(fc2.sample - fc1.sample, 1e-6);
    FrameCoordinate fc3 = cam.frame_coordinate(qcam.sc_look_vector(fc1, 0), 0);
    BOOST_CHECK_SMALL(fc3.line - fc1.line, 1e-6);
    BOOST_CHECK_SMALL(fc3.sample - fc1.sample, 1e-6);
  }
  // Below 1 works too.
  cam.delta_sample_pair(0.5);
  FrameCoordinate fc(-0.5, 0.75);
  FrameCoordinate fc2 = cam.frame_coordinate(cam.sc_look_vector(fc, 0), 0);
  BOOST_CHECK_SMALL(fc2.sample - fc.sample, 1e-6);
  BOOST_CHECK_SMALL(fc2.line - fc.line, 1e-6);
}

BOOST_AUTO_TEST_CASE(gfm_test)
{
  blitz::Array<double, 1> k_radial(3);
  k_radial = -0.00734339259200545000000, 0.00002837587863624170000,
  0.00000001284198912402710;
  // SPICE OD_K uses opposite sign convention
  k_radial *= -1;
  double focal_length = 352.9271664;
  double pitch = 7e-3;
  int left_masked = 38;
  CameraRadialDistortion rcam(
      boost::math::quaternion<double>(1, 0, 0, 0), k_radial, 2048, 2048, pitch,
      pitch, focal_length,
      FrameCoordinate(0.430442527 - 0.5, 2543.46099 - 0.5 + left_masked));
  GlasGfmCamera cam(rcam, 0, 10, 10, "N", 1.45, rcam.focal_length() * 1e-3);
  BOOST_CHECK_EQUAL(cam.number_band(), 1);
  BOOST_CHECK_EQUAL(cam.number_line(0), 2048);
  BOOST_CHECK_EQUAL(cam.number_sample(0), 2048);
  BOOST_CHECK_CLOSE(cam.focal_length(), focal_length * 1e-3, 1e-4);
  BOOST_CHECK_EQUAL(cam.sensor_type(), "F");
  //int step = 1;
  int test_step = 20;
  for(int i = 0; i < cam.number_line(0); i += test_step)
    for(int j = 0; j < cam.number_sample(0); j += test_step) {
      if(false)
        if(j == 0 && i % 10 == 0)
          std::cerr << "Starting line " << i << "\n";
      FrameCoordinate fc(i, j);
      BOOST_CHECK(
          fabs(rcam.frame_coordinate(cam.sc_look_vector(fc, 0), 0).line -
               fc.line) < 1e-3);
      BOOST_CHECK(
          fabs(rcam.frame_coordinate(cam.sc_look_vector(fc, 0), 0).sample -
               fc.sample) < 1e-3);
      BOOST_CHECK(
          fabs(cam.frame_coordinate(rcam.sc_look_vector(fc, 0), 0).line -
               fc.line) < 1e-3);
      BOOST_CHECK(
          fabs(cam.frame_coordinate(rcam.sc_look_vector(fc, 0), 0).sample -
               fc.sample) < 1e-3);
      FrameCoordinateWithDerivative fc2(AutoDerivative<double>(i, 0, 2),
                                        AutoDerivative<double>(j, 1, 2));
      BOOST_CHECK(fabs(rcam.frame_coordinate_with_derivative(
                               cam.sc_look_vector_with_derivative(fc2, 0), 0)
                           .line.value() -
                       fc2.line.value()) < 1e-3);
      BOOST_CHECK(fabs(rcam.frame_coordinate_with_derivative(
                               cam.sc_look_vector_with_derivative(fc2, 0), 0)
                           .sample.value() -
                       fc2.sample.value()) < 1e-3);
      BOOST_CHECK(fabs(cam.frame_coordinate_with_derivative(
                              rcam.sc_look_vector_with_derivative(fc2, 0), 0)
                           .line.value() -
                       fc2.line.value()) < 1e-3);
      BOOST_CHECK(fabs(cam.frame_coordinate_with_derivative(
                              rcam.sc_look_vector_with_derivative(fc2, 0), 0)
                           .sample.value() -
                       fc2.sample.value()) < 1e-3);
    }
}

BOOST_AUTO_TEST_CASE(glas_test)
{
  blitz::Array<double, 1> k_radial(3);
  k_radial = -0.00734339259200545000000, 0.00002837587863624170000,
  0.00000001284198912402710;
  // SPICE OD_K uses opposite sign convention
  k_radial *= -1;
  double focal_length = 352.9271664;
  double pitch = 7e-3;
  int left_masked = 38;
  CameraRadialDistortion rcam(
      boost::math::quaternion<double>(1, 0, 0, 0), k_radial, 1, 2048, pitch,
      pitch, focal_length,
      FrameCoordinate(0.430442527 - 0.5, 2543.46099 - 0.5 + left_masked));
  GlasGfmCamera cam(rcam, 0, 8, "N", 1.45, rcam.focal_length() * 1e-3);
  BOOST_CHECK_EQUAL(cam.number_band(), 1);
  BOOST_CHECK_EQUAL(cam.number_line(0), 1);
  BOOST_CHECK_EQUAL(cam.number_sample(0), 2048);
  BOOST_CHECK_CLOSE(cam.focal_length(), focal_length * 1e-3, 1e-4);
  BOOST_CHECK_EQUAL(cam.sensor_type(), "S");
  //int step = 1;
  int test_step = 20;
  for(int i = 0; i < cam.number_line(0); i += test_step)
    for(int j = 0; j < cam.number_sample(0); j += test_step) {
      if(false)
        if(j == 0 && i % 10 == 0)
          std::cerr << "Starting line " << i << "\n";
      FrameCoordinate fc(i, j);
      BOOST_CHECK(
          fabs(rcam.frame_coordinate(cam.sc_look_vector(fc, 0), 0).line -
               fc.line) < 1e-3);
      BOOST_CHECK(
          fabs(rcam.frame_coordinate(cam.sc_look_vector(fc, 0), 0).sample -
               fc.sample) < 1e-3);
      BOOST_CHECK(
          fabs(cam.frame_coordinate(rcam.sc_look_vector(fc, 0), 0).line -
               fc.line) < 1e-3);
      BOOST_CHECK(
          fabs(cam.frame_coordinate(rcam.sc_look_vector(fc, 0), 0).sample -
               fc.sample) < 1e-3);
      FrameCoordinateWithDerivative fc2(AutoDerivative<double>(i, 0, 2),
                                        AutoDerivative<double>(j, 1, 2));
      BOOST_CHECK(fabs(rcam.frame_coordinate_with_derivative(
                               cam.sc_look_vector_with_derivative(fc2, 0), 0)
                           .line.value() -
                       fc2.line.value()) < 1e-3);
      BOOST_CHECK(fabs(rcam.frame_coordinate_with_derivative(
                               cam.sc_look_vector_with_derivative(fc2, 0), 0)
                           .sample.value() -
                       fc2.sample.value()) < 1e-3);
      BOOST_CHECK(fabs(cam.frame_coordinate_with_derivative(
                              rcam.sc_look_vector_with_derivative(fc2, 0), 0)
                           .line.value() -
                       fc2.line.value()) < 1e-3);
      BOOST_CHECK(fabs(cam.frame_coordinate_with_derivative(
                              rcam.sc_look_vector_with_derivative(fc2, 0), 0)
                           .sample.value() -
                       fc2.sample.value()) < 1e-3);
    }
  double max_line_diff, max_sample_diff;
  cam.compare_camera(rcam, max_line_diff, max_sample_diff);
  BOOST_CHECK(max_line_diff < 1e-2);
  BOOST_CHECK(max_sample_diff < 1e-2);
}

BOOST_AUTO_TEST_CASE(glas_test2)
{
  // This was a problem case we investigated. This has been fixed (we
  // were assuming line_is_y, which isn't the case this camera), but
  // leave test stubbed out here.
  return;
  std::shared_ptr<CameraRadialDistortion> cam =
      serialize_read<CameraRadialDistortion>(
          "/bigdata/smyth/MiplMarsTest/test_cam.xml");
  GlasGfmCamera gcam(*cam, 0, 100);
  double max_line_diff, max_sample_diff;
  gcam.compare_camera(*cam, max_line_diff, max_sample_diff);
  std::cerr << "max_line_diff:   " << max_line_diff << "\n"
            << "max_sample_diff: " << max_sample_diff << "\n";
}

BOOST_AUTO_TEST_CASE(sensor_s_from_quaternion_camera_both_orientations)
{
  // A camera fit to a QuaternionCamera reproduces it, whether the
  // sample direction is mostly x or mostly y on the focal plane.
  for(QuaternionCamera::FrameConvention fconv :
      {QuaternionCamera::LINE_IS_X, QuaternionCamera::LINE_IS_Y}) {
    QuaternionCamera qcam(boost::math::quaternion<double>(1, 0, 0, 0), 1, 256,
                          0.01 / 128, 0.01 / 128, 1.2, FrameCoordinate(0, 128),
                          fconv);
    GlasGfmCamera cam(qcam, 0, 16, "N", 1.45, 1.2);
    BOOST_CHECK_EQUAL(cam.sensor_type(), "S");
    BOOST_CHECK_CLOSE(cam.delta_sample_pair(), 16, 1e-10);
    BOOST_CHECK_EQUAL(cam.field_alignment().rows(), 16);
    BOOST_CHECK_EQUAL(cam.field_alignment().cols(), 4);
    double max_line_diff, max_sample_diff;
    cam.compare_camera(qcam, max_line_diff, max_sample_diff);
    BOOST_CHECK(max_line_diff < 1e-2);
    BOOST_CHECK(max_sample_diff < 1e-2);
    // Extended (outside the real detector) in sample; GLAS only defines line 0
    for(const FrameCoordinate& fc :
        {FrameCoordinate(0, 100), FrameCoordinate(0, -20),
         FrameCoordinate(0, 300)}) {
      FrameCoordinate fc2 = cam.frame_coordinate(qcam.sc_look_vector(fc, 0), 0);
      BOOST_CHECK_SMALL(fc2.line - fc.line, 1e-2);
      BOOST_CHECK_SMALL(fc2.sample - fc.sample, 1e-2);
    }
    double xfp, yfp;
    cam.frame_coordinate_to_xy(FrameCoordinate(0, 128), 0, xfp, yfp);
    BOOST_CHECK(fabs(xfp) < 1e-3);
    BOOST_CHECK(fabs(yfp) < 1e-3);
    // Wrong size camera
    QuaternionCamera qcam2(boost::math::quaternion<double>(1, 0, 0, 0), 1, 100,
                           0.01 / 128, 0.01 / 128, 1.2, FrameCoordinate(0, 50),
                           fconv);
    BOOST_CHECK_THROW(cam.compare_camera(qcam2, max_line_diff, max_sample_diff),
                      Exception);
  }
}

namespace {
// Several threads share Cam right after a parameter change, so the field
// angle map helper sets up its cache while they run. Each answer must
// equal Serial's (the same camera used by one thread), exactly. Returns
// the number wrong (Boost.Test isn't thread safe, so the threads only
// count).
int threads_wrong(GlasGfmCamera& Cam, GlasGfmCamera& Serial,
                  const std::vector<FrameCoordinate>& Fc)
{
  blitz::Array<double, 1> p = Cam.parameter().copy();
  p(0) += 1e-4;
  Cam.parameter(p);
  Serial.parameter(p);
  struct Value {
    std::array<double, 3> look;
    double line, sample;
    bool operator==(const Value&) const = default;
  };
  auto value = [](const GlasGfmCamera& C, const FrameCoordinate& F) {
    ScLookVector lv = C.sc_look_vector(F, 0);
    FrameCoordinate f2 = C.frame_coordinate(lv, 0);
    return Value{.look = lv.look_vector, .line = f2.line, .sample = f2.sample};
  };
  std::vector<Value> expect;
  expect.reserve(Fc.size());
  for(const auto& f : Fc)
    expect.push_back(value(Serial, f));
  const std::size_t nthread = 4;
  std::atomic<int> nbad{0};
  // Start together, so the first calls overlap.
  std::latch start(static_cast<std::ptrdiff_t>(nthread));
  ThreadErrors errs;
  std::vector<std::thread> workers;
  workers.reserve(nthread);
  for(std::size_t th = 0; th < nthread; ++th)
    workers.emplace_back(errs.wrap([&] {
      start.arrive_and_wait();
      for(std::size_t i = 0; i < Fc.size(); ++i)
        if(!(value(Cam, Fc[i]) == expect[i]))
          ++nbad;
    }));
  for(auto& w : workers)
    w.join();
  errs.rethrow();
  return nbad.load();
}
}

BOOST_AUTO_TEST_CASE(threads)
{
  // The GLAS ("S", GlasFa) model.
  QuaternionCamera qcam(boost::math::quaternion<double>(1, 0, 0, 0), 1, 256,
                        0.01 / 128, 0.01 / 128, 1.2, FrameCoordinate(0, 128),
                        QuaternionCamera::LINE_IS_Y);
  GlasGfmCamera glas(qcam, 0, 16, "N", 1.45, 1.2);
  GlasGfmCamera glas_serial(qcam, 0, 16, "N", 1.45, 1.2);
  BOOST_REQUIRE_EQUAL(glas.sensor_type(), "S");
  std::vector<FrameCoordinate> fc;
  for(int smp = -10; smp < 270; smp += 7)
    fc.emplace_back(0, smp);
  BOOST_CHECK_EQUAL(threads_wrong(glas, glas_serial, fc), 0);
  // The GFM ("F", GfmFa) model.
  QuaternionCamera qcam2(boost::math::quaternion<double>(1, 0, 0, 0), 64, 64,
                         0.01 / 32, 0.01 / 32, 1.2, FrameCoordinate(32, 32));
  GlasGfmCamera gfm(qcam2, 0, 8, 8, "N", 1.45, 1.2);
  GlasGfmCamera gfm_serial(qcam2, 0, 8, 8, "N", 1.45, 1.2);
  BOOST_REQUIRE_EQUAL(gfm.sensor_type(), "F");
  fc.clear();
  for(int ln = 0; ln < 64; ln += 9)
    for(int smp = 0; smp < 64; smp += 9)
      fc.emplace_back(ln, smp);
  BOOST_CHECK_EQUAL(threads_wrong(gfm, gfm_serial, fc), 0);
}

BOOST_AUTO_TEST_CASE(parameters)
{
  QuaternionCamera qcam(boost::math::quaternion<double>(1, 0, 0, 0), 1, 256,
                        0.01 / 128, 0.01 / 128, 1.2, FrameCoordinate(0, 128),
                        QuaternionCamera::LINE_IS_Y);
  GlasGfmCamera cam(qcam, 0, 16, "N", 1.45, 1.2);
  BOOST_CHECK_EQUAL(cam.parameter_name().size(), 4u);
  BOOST_CHECK_EQUAL(cam.parameter().rows(), 4);
  BOOST_CHECK_EQUAL(cam.parameter_with_derivative().rows(), 4);
  // Parameters are Euler angles and focal length
  blitz::Array<double, 1> p(4);
  p = 1e-3, -2e-3, 3e-3, 1.25;
  cam.parameter(p);
  blitz::Array<double, 1> p2 = cam.parameter();
  for(int i = 0; i < 4; ++i)
    BOOST_CHECK_SMALL(p2(i) - p(i), 1e-10);
  BOOST_CHECK_CLOSE(cam.focal_length(), 1.25, 1e-10);
  blitz::Array<double, 1> ang = cam.angoff();
  BOOST_CHECK_EQUAL(ang.rows(), 3);
  cam.angoff(ang);
  blitz::Array<double, 1> p3 = cam.parameter();
  for(int i = 0; i < 4; ++i)
    BOOST_CHECK_SMALL(p3(i) - p(i), 1e-9);
  // Look vector / frame coordinate still consistent after a change
  for(double smp : {10.0, 128.0, 240.0}) {
    FrameCoordinate fc(0, smp);
    FrameCoordinate fc2 = cam.frame_coordinate(cam.sc_look_vector(fc, 0), 0);
    BOOST_CHECK_SMALL(fc2.line - fc.line, 1e-5);
    BOOST_CHECK_SMALL(fc2.sample - fc.sample, 1e-5);
  }
  // Changing the focal length scales the angular size of a pixel
  GlasGfmCamera cam0(qcam, 0, 16, "N", 1.45, 1.2);
  ScLookVector sl0 = cam0.sc_look_vector(FrameCoordinate(0, 200), 0);
  blitz::Array<double, 1> pf(4);
  pf = 0, 0, 0, 2.4;
  cam0.parameter(pf);
  ScLookVector sl1 = cam0.sc_look_vector(FrameCoordinate(0, 200), 0);
  double ang0 = atan2(sl0.look_vector[1], sl0.look_vector[2]);
  double ang1 = atan2(sl1.look_vector[1], sl1.look_vector[2]);
  double angx0 = atan2(sl0.look_vector[0], sl0.look_vector[2]);
  double angx1 = atan2(sl1.look_vector[0], sl1.look_vector[2]);
  double tot0 = hypot(ang0, angx0), tot1 = hypot(ang1, angx1);
  BOOST_CHECK_CLOSE(tot1, tot0 / 2, 1.0);
  // Failures
  blitz::Array<double, 1> bad(3);
  bad = 0;
  BOOST_CHECK_THROW(cam.parameter(bad), Exception);
  BOOST_CHECK_THROW(cam.angoff(bad(blitz::Range(0, 1))), Exception);
  BOOST_CHECK_THROW(cam.ppoff(bad(blitz::Range(0, 1))), Exception);
  cam.ppoff(bad);
  BOOST_CHECK_EQUAL(cam.ppoff().rows(), 3);
  BOOST_CHECK_THROW(cam.delta_sample_pair(0), Exception);
  BOOST_CHECK_THROW(cam.delta_sample_pair(-3), Exception);
  BOOST_CHECK_THROW(cam.sample_number_first(3), Exception);
  cam.sample_number_first(0);
}

BOOST_AUTO_TEST_CASE(parameter_derivative)
{
  // Derivative of frame coordinate with respect to the parameters, versus
  // finite differences.
  QuaternionCamera qcam(boost::math::quaternion<double>(1, 0, 0, 0), 1, 256,
                        0.01 / 128, 0.01 / 128, 1.2, FrameCoordinate(0, 128),
                        QuaternionCamera::LINE_IS_Y);
  GlasGfmCamera cam(qcam, 0, 16, "N", 1.45, 1.2);
  blitz::Array<double, 1> p0(4);
  p0 = 1e-3, -2e-3, 3e-3, 1.2;
  cam.parameter(p0);
  ScLookVector sl = qcam.sc_look_vector(FrameCoordinate(0.3, 90), 0);
  ArrayAd<double, 1> pad(4, 4);
  pad.value() = p0;
  pad.jacobian() = 0;
  for(int i = 0; i < 4; ++i)
    pad.jacobian()(i, i) = 1;
  cam.parameter_with_derivative(pad);
  FrameCoordinateWithDerivative fcd =
      cam.frame_coordinate_with_derivative(ScLookVectorWithDerivative(sl), 0);
  FrameCoordinate fc0 = cam.frame_coordinate(sl, 0);
  BOOST_CHECK_SMALL(fcd.line.value() - fc0.line, 1e-8);
  BOOST_CHECK_SMALL(fcd.sample.value() - fc0.sample, 1e-8);
  BOOST_REQUIRE_EQUAL(fcd.sample.number_variable(), 4);
  std::array<double, 4> eps = {1e-6, 1e-6, 1e-6, 1e-6};
  for(int i = 0; i < 4; ++i) {
    blitz::Array<double, 1> pp(p0.copy()), pm(p0.copy());
    pp(i) += eps[static_cast<std::size_t>(i)];
    pm(i) -= eps[static_cast<std::size_t>(i)];
    cam.parameter(pp);
    FrameCoordinate fp = cam.frame_coordinate(sl, 0);
    cam.parameter(pm);
    FrameCoordinate fm = cam.frame_coordinate(sl, 0);
    double dl = (fp.line - fm.line) / (2 * eps[static_cast<std::size_t>(i)]);
    double ds =
        (fp.sample - fm.sample) / (2 * eps[static_cast<std::size_t>(i)]);
    BOOST_CHECK_SMALL(fcd.line.gradient()(i) - dl,
                      1e-3 * std::max(1.0, fabs(dl)));
    BOOST_CHECK_SMALL(fcd.sample.gradient()(i) - ds,
                      1e-3 * std::max(1.0, fabs(ds)));
  }
}

BOOST_AUTO_TEST_CASE(misc_accessors_and_failures)
{
  GlasGfmCamera cam;
  cam.delta_sample_pair(128);
  blitz::Array<double, 2> fa(2, 4);
  fa = -0.00765, 0, 0, 0, 0, 0, 0.00765, 0;
  cam.field_alignment(fa);
  cam.band_type("N");
  cam.band_wavelength(2.5);
  cam.band_index(std::vector<int>(1, 3));
  BOOST_CHECK_EQUAL(cam.band_type(), "N");
  BOOST_CHECK_CLOSE(cam.band_wavelength(), 2.5, 1e-10);
  BOOST_CHECK_EQUAL(cam.band_index()[0], 3);
  cam.fit_epsilon(true);
  cam.fit_beta(true);
  cam.fit_delta(false);
  cam.fit_focal_length(true);
  BOOST_CHECK(cam.fit_epsilon());
  BOOST_CHECK(cam.fit_beta());
  BOOST_CHECK(!cam.fit_delta());
  BOOST_CHECK(cam.fit_focal_length());
  blitz::Array<bool, 1> m = cam.parameter_mask();
  BOOST_CHECK(m(0) && m(1) && !m(2) && m(3));
  cam.focal_length(2.0);
  BOOST_CHECK_CLOSE(cam.focal_length(), 2.0, 1e-10);
  cam.set_number_sample(512);
  BOOST_CHECK_EQUAL(cam.number_sample(0), 512);
  cam.set_number_line(1);
  BOOST_CHECK_EQUAL(cam.number_line(0), 1);
  BOOST_CHECK_THROW(cam.number_line(1), Exception);
  BOOST_CHECK_THROW(cam.sc_look_vector(FrameCoordinate(0, 0), 1), Exception);
  BOOST_CHECK_THROW(cam.frame_coordinate(ScLookVector(0, 0, 1), 1), Exception);
  std::ostringstream os;
  os << cam;
  BOOST_CHECK(os.str().contains("GlasGfmCamera"));
  BOOST_CHECK(os.str().contains("Focal length:      2"));
  // Frame to spacecraft rotation, round trip
  boost::math::quaternion<double> q(0.9, 0.1, 0.2, 0.3);
  q /= abs(q);
  cam.frame_to_sc(q);
  boost::math::quaternion<double> q2 = cam.frame_to_sc();
  BOOST_CHECK_SMALL(q2.R_component_1() - q.R_component_1(), 1e-12);
  BOOST_CHECK_SMALL(q2.R_component_4() - q.R_component_4(), 1e-12);
  // "F" type (frame) camera is only allowed to call frame things
  GlasGfmCamera fcam(10, 10);
  BOOST_CHECK_EQUAL(fcam.sensor_type(), "F");
  QuaternionCamera qs(boost::math::quaternion<double>(1, 0, 0, 0), 1, 256,
                      0.01 / 128, 0.01 / 128, 1.2, FrameCoordinate(0, 128));
  BOOST_CHECK_THROW(fcam.field_alignment_fit(qs, 16), Exception);
  GlasGfmCamera scam(1, 256);
  QuaternionCamera qf(boost::math::quaternion<double>(1, 0, 0, 0), 20, 20, 0.01,
                      0.01, 1.2, FrameCoordinate(10, 10));
  BOOST_CHECK_THROW(scam.field_alignment_block(qf, 5, 5), Exception);
  BOOST_CHECK_THROW(scam.field_alignment_fit(qf, 16), Exception);
  // Sample count that isn't divisible by the pair spacing
  BOOST_CHECK_THROW(scam.field_alignment_fit(qs, 100), Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<Camera> cam(new GlasGfmCamera());
  std::string d = serialize_write_string(cam);
  if(false)
    std::cerr << d;
  std::shared_ptr<Camera> camr = serialize_read_string<Camera>(d);
}

BOOST_AUTO_TEST_SUITE_END()
