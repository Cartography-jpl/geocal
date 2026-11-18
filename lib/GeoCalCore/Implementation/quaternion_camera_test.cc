#include <memory>
#include "unit_test_support.h"
#include "quaternion_camera.h"
#include "ecr.h"
#include "geodetic.h"
#include "eci_tod.h"
#include "orbit.h"
#include "constant.h"
#include <array>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(quaternion_camera, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  // u sample, v line.
  // Output is longitude, latitude, height, line, sample
  QuaternionCamera cam(boost::math::quaternion<double>(1, 0, 0, 0), 3375, 3648,
                       1.0 / 2500000, 1.0 / 2500000, 1.0,
                       FrameCoordinate(1688.0, 1824.5),
                       QuaternionCamera::LINE_IS_Y);
  BOOST_CHECK_CLOSE(cam.focal_length(), 1.0, 1e-4);
  BOOST_CHECK_CLOSE(cam.line_pitch(), 1.0 / 2500000, 1e-4);
  BOOST_CHECK_CLOSE(cam.sample_pitch(), 1.0 / 2500000, 1e-4);
  BOOST_CHECK_CLOSE(cam.principal_point(0).line, 1688, 1e-4);
  BOOST_CHECK_CLOSE(cam.principal_point(0).sample, 1824.5, 1e-4);
  BOOST_CHECK_EQUAL(cam.number_line(0), 3375);
  BOOST_CHECK_EQUAL(cam.number_sample(0), 3648);
  BOOST_CHECK_EQUAL(cam.number_band(), 1);
}

BOOST_AUTO_TEST_CASE(jac_test)
{
  // Compare finite difference jacobian to what we calculate using
  // AutoDerivative.
  QuaternionCamera cam(
      quat_rot("zyx", 0.1, 0.2, 0.3), 3375, 3648, 1.0 / 2500000, 1.0 / 2500000,
      1.0, FrameCoordinate(1688.0, 1824.5), QuaternionCamera::LINE_IS_Y);
  // Print out parameter, useful if we are diagnosing and issue.
  if(0)
    for(int i = 0; i < cam.parameter().rows(); ++i)
      std::cerr << i << ": " << cam.parameter()(i) << " "
                << cam.parameter_name()[static_cast<std::size_t>(i)] << "\n";
  cam.add_identity_gradient();
  FrameCoordinate fc(3375, 3648);
  ScLookVector slv = cam.sc_look_vector(fc, 0);
  ScLookVectorWithDerivative slvwd = cam.sc_look_vector_with_derivative(fc, 0);
  FrameCoordinateWithDerivative fcwd =
      cam.frame_coordinate_with_derivative(slv, 0);
  blitz::Array<double, 1> eps(8);
  eps = 0.00001, 0.00001, 0.00001, 1e-9, 1e-9, 0.001, 0.1, 0.1;
  blitz::Array<double, 2> jac_fd(3, 8);
  blitz::Array<double, 2> jac_calc(3, 8);
  jac_calc(0, blitz::Range::all()) = slvwd.look_vector[0].gradient();
  jac_calc(1, blitz::Range::all()) = slvwd.look_vector[1].gradient();
  jac_calc(2, blitz::Range::all()) = slvwd.look_vector[2].gradient();
  blitz::Array<double, 2> jac2_fd(2, 8);
  blitz::Array<double, 2> jac2_calc(2, 8);
  jac2_calc(0, blitz::Range::all()) = fcwd.line.gradient();
  jac2_calc(1, blitz::Range::all()) = fcwd.sample.gradient();
  blitz::Array<double, 1> p0 = cam.parameter();
  for(int i = 0; i < 8; ++i) {
    blitz::Array<double, 1> p(p0.copy());
    p(i) += eps(i);
    cam.parameter(p);
    ScLookVector slvp = cam.sc_look_vector(fc, 0);
    for(int j = 0; j < 3; ++j)
      jac_fd(j, i) = (slvp.look_vector[static_cast<std::size_t>(j)] -
                      slv.look_vector[static_cast<std::size_t>(j)]) /
                     eps(i);
    FrameCoordinate fcp = cam.frame_coordinate(slv, 0);
    jac2_fd(0, i) = (fcp.line - fc.line) / eps(i);
    jac2_fd(1, i) = (fcp.sample - fc.sample) / eps(i);
  }
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_calc, jac_fd, 1e-3);
  // These are wildly different in scale, so check each item
  // separately so it can be scaled.
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 8; ++j)
      if(fabs(jac2_calc(i, j)) > 0)
        BOOST_CHECK_CLOSE(jac2_calc(i, j), jac2_fd(i, j), 1.0);
      else {
        BOOST_CHECK(fabs(jac2_fd(i, j)) < 2e-1);
      }
}

// This attempts to match the results of the sc2rpc unit tests.
// **NOTE** We get results that are about 7 meters different than what
// sc2rpc gets. This was tracked down to what I believe is a more
// accurate calculation the spice toolkit for J2000 to ECEF.  We allow
// a 10 meter error in comparing to sc2rpc.

BOOST_AUTO_TEST_CASE(sc2rpc)
{
  Time t = Time::time_acs(215077459.472);
  std::shared_ptr<EciTod> eci_tod =
      std::make_shared<EciTod>(3435100.496, 945571.538, -6053387.573);
  std::array<double, 3> vel = {{0, 0, 0}};
  boost::math::quaternion<double> sc_to_ci(0.946366, 0.0, -0.323096813, 0.0);
  QuaternionOrbitData od(t, eci_tod, vel, sc_to_ci);
  QuaternionCamera cam(boost::math::quaternion<double>(1, 0, 0, 0), 3375, 3648,
                       1.0 / 2500000, 1.0 / 2500000, 1.0,
                       FrameCoordinate(1688.0, 1824.5),
                       QuaternionCamera::LINE_IS_Y);
  std::shared_ptr<CartesianFixed> pt =
      od.reference_surface_intersect_approximate(cam,
                                                 FrameCoordinate(3375, 3648));
  Ecr pt_ecr(*pt);
  Geodetic pt_geod(-60.3162137, 47.2465154);
  BOOST_CHECK(distance(pt_geod, *pt) < 10.0);
  //  std::cerr << distance(pt_geod, *pt) << "\n";
  pt = od.reference_surface_intersect_approximate(cam, FrameCoordinate(1, 3648),
                                                  0, 200);
  pt_geod = Geodetic(-60.3179857, 47.2296261, 199.9997909);
  BOOST_CHECK(distance(pt_geod, *pt) < 10.0);
  //  std::cerr << distance(pt_geod, *pt) << "\n";
  pt = od.reference_surface_intersect_approximate(cam, FrameCoordinate(3375, 1),
                                                  0, 100);
  pt_geod = Geodetic(-60.3247623, 47.2509243, 99.9998955);
  BOOST_CHECK(distance(pt_geod, *pt) < 10.0);
  //  std::cerr << distance(pt_geod, *pt) << "\n";
}

BOOST_AUTO_TEST_CASE(compare_simple_camera)
{
  // Make sure we duplicate what a SimpleCamera generates.
  SimpleCamera cam1;
  QuaternionCamera cam2(
      quat_rot_z(cam1.epsilon()) * quat_rot_y(cam1.beta()) *
          quat_rot_x(cam1.delta()),
      cam1.number_line(0), cam1.number_sample(0), cam1.line_pitch() / 1e-3,
      cam1.sample_pitch() / 1e-3, cam1.focal_length() / 1e-3,
      FrameCoordinate(cam1.number_line(0) / 2.0, cam1.number_sample(0) / 2.0));
  FrameCoordinate fc(0, 0);
  BOOST_CHECK(fabs(cam2.frame_coordinate(cam1.sc_look_vector(fc, 0), 0).line -
                   fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam2.frame_coordinate(cam1.sc_look_vector(fc, 0), 0).sample -
                   fc.sample) < 1e-6);
  BOOST_CHECK(fabs(cam1.frame_coordinate(cam2.sc_look_vector(fc, 0), 0).line -
                   fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam1.frame_coordinate(cam2.sc_look_vector(fc, 0), 0).sample -
                   fc.sample) < 1e-6);
  fc = FrameCoordinate(10, 0);
  BOOST_CHECK(fabs(cam2.frame_coordinate(cam1.sc_look_vector(fc, 0), 0).line -
                   fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam2.frame_coordinate(cam1.sc_look_vector(fc, 0), 0).sample -
                   fc.sample) < 1e-6);
  BOOST_CHECK(fabs(cam1.frame_coordinate(cam2.sc_look_vector(fc, 0), 0).line -
                   fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam1.frame_coordinate(cam2.sc_look_vector(fc, 0), 0).sample -
                   fc.sample) < 1e-6);
  fc = FrameCoordinate(0, 1504);
  BOOST_CHECK(fabs(cam2.frame_coordinate(cam1.sc_look_vector(fc, 0), 0).line -
                   fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam2.frame_coordinate(cam1.sc_look_vector(fc, 0), 0).sample -
                   fc.sample) < 1e-6);
  BOOST_CHECK(fabs(cam1.frame_coordinate(cam2.sc_look_vector(fc, 0), 0).line -
                   fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam1.frame_coordinate(cam2.sc_look_vector(fc, 0), 0).sample -
                   fc.sample) < 1e-6);
  fc = FrameCoordinate(10, 1504);
  BOOST_CHECK(fabs(cam2.frame_coordinate(cam1.sc_look_vector(fc, 0), 0).line -
                   fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam2.frame_coordinate(cam1.sc_look_vector(fc, 0), 0).sample -
                   fc.sample) < 1e-6);
  BOOST_CHECK(fabs(cam1.frame_coordinate(cam2.sc_look_vector(fc, 0), 0).line -
                   fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam1.frame_coordinate(cam2.sc_look_vector(fc, 0), 0).sample -
                   fc.sample) < 1e-6);
  fc = FrameCoordinate(-10, 1504);
  BOOST_CHECK(fabs(cam2.frame_coordinate(cam1.sc_look_vector(fc, 0), 0).line -
                   fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam2.frame_coordinate(cam1.sc_look_vector(fc, 0), 0).sample -
                   fc.sample) < 1e-6);
  BOOST_CHECK(fabs(cam1.frame_coordinate(cam2.sc_look_vector(fc, 0), 0).line -
                   fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam1.frame_coordinate(cam2.sc_look_vector(fc, 0), 0).sample -
                   fc.sample) < 1e-6);
  fc = FrameCoordinate(-10, -1504);
  BOOST_CHECK(fabs(cam2.frame_coordinate(cam1.sc_look_vector(fc, 0), 0).line -
                   fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam2.frame_coordinate(cam1.sc_look_vector(fc, 0), 0).sample -
                   fc.sample) < 1e-6);
  BOOST_CHECK(fabs(cam1.frame_coordinate(cam2.sc_look_vector(fc, 0), 0).line -
                   fc.line) < 1e-6);
  BOOST_CHECK(fabs(cam1.frame_coordinate(cam2.sc_look_vector(fc, 0), 0).sample -
                   fc.sample) < 1e-6);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<Camera> cam(new QuaternionCamera(
      boost::math::quaternion<double>(1, 0, 0, 0), 3375, 3648, 1.0 / 2500000,
      1.0 / 2500000, 1.0, FrameCoordinate(1688.0, 1824.5),
      QuaternionCamera::LINE_IS_Y));
  std::string d = serialize_write_string(cam);
  if(false)
    std::cerr << d;
  std::shared_ptr<QuaternionCamera> camr =
      serialize_read_string<QuaternionCamera>(d);
  FrameCoordinate f1(1, 2);
  ScLookVector sl = cam->sc_look_vector(f1, 0);
  FrameCoordinate f2 = camr->frame_coordinate(sl, 0);
  FrameCoordinate f3 = cam->frame_coordinate(sl, 0);
  BOOST_CHECK_CLOSE(f2.line, f1.line, 1e-4);
  BOOST_CHECK_CLOSE(f2.sample, f1.sample, 1e-4);
  BOOST_CHECK_CLOSE(camr->focal_length(), 1.0, 1e-4);
  BOOST_CHECK_CLOSE(camr->line_pitch(), 1.0 / 2500000, 1e-4);
  BOOST_CHECK_CLOSE(camr->sample_pitch(), 1.0 / 2500000, 1e-4);
  BOOST_CHECK_CLOSE(camr->principal_point(0).line, 1688, 1e-4);
  BOOST_CHECK_CLOSE(camr->principal_point(0).sample, 1824.5, 1e-4);
  BOOST_CHECK_EQUAL(camr->number_line(0), 3375);
  BOOST_CHECK_EQUAL(camr->number_sample(0), 3648);
  BOOST_CHECK_EQUAL(camr->number_band(), 1);
}

namespace {
// Focal length 100 mm, pitch 0.01 mm (so 1 pixel is 0.01 mm), principal point
// line 50.5, sample 100.5, identity frame_to_sc.
QuaternionCamera make_cam(QuaternionCamera::FrameConvention fcv,
                          QuaternionCamera::FrameDirection ld,
                          QuaternionCamera::FrameDirection sd)
{
  return QuaternionCamera(boost::math::quaternion<double>(1, 0, 0, 0), 100, 200,
                          0.01, 0.02, 100.0, FrameCoordinate(50.5, 100.5), fcv,
                          ld, sd);
}
}

BOOST_AUTO_TEST_CASE(frame_conventions_hand_calculation)
{
  // Pixel offset of 20 lines and 5 samples from the principal point. Line
  // pitch is 0.01 mm and sample pitch is 0.02 mm, so 0.2 mm in line and 0.1 mm
  // in sample on the focal plane, with focal length 100 mm. The look vector
  // is (x, y, f) in the focal plane coordinates, where x and y depend on the
  // convention.
  struct Case {
    QuaternionCamera::FrameConvention conv;
    QuaternionCamera::FrameDirection ld, sd;
    double x, y; // Expected look vector x and y at unit z
  };
  const auto P = QuaternionCamera::INCREASE_IS_POSITIVE;
  const auto N = QuaternionCamera::INCREASE_IS_NEGATIVE;
  const auto X = QuaternionCamera::LINE_IS_X;
  const auto Y = QuaternionCamera::LINE_IS_Y;
  FrameCoordinate fc2(70.5, 105.5);
  auto cases = std::to_array<Case>(
      {{.conv = X, .ld = P, .sd = P, .x = 0.2 / 100, .y = 0.1 / 100},
       {.conv = X, .ld = N, .sd = P, .x = -0.2 / 100, .y = 0.1 / 100},
       {.conv = X, .ld = P, .sd = N, .x = 0.2 / 100, .y = -0.1 / 100},
       {.conv = X, .ld = N, .sd = N, .x = -0.2 / 100, .y = -0.1 / 100},
       {.conv = Y, .ld = P, .sd = P, .x = 0.1 / 100, .y = 0.2 / 100},
       {.conv = Y, .ld = N, .sd = P, .x = 0.1 / 100, .y = -0.2 / 100},
       {.conv = Y, .ld = P, .sd = N, .x = -0.1 / 100, .y = 0.2 / 100},
       {.conv = Y, .ld = N, .sd = N, .x = -0.1 / 100, .y = -0.2 / 100}});
  for(const Case& c : cases) {
    QuaternionCamera cam = make_cam(c.conv, c.ld, c.sd);
    ScLookVector slv = cam.sc_look_vector(fc2, 0);
    BOOST_CHECK_SMALL(slv.look_vector[0] / slv.look_vector[2] - c.x, 1e-12);
    BOOST_CHECK_SMALL(slv.look_vector[1] / slv.look_vector[2] - c.y, 1e-12);
    // Round trip
    FrameCoordinate fcr = cam.frame_coordinate(slv, 0);
    BOOST_CHECK_SMALL(fcr.line - fc2.line, 1e-8);
    BOOST_CHECK_SMALL(fcr.sample - fc2.sample, 1e-8);
    // Focal plane coordinates
    double xfp, yfp;
    cam.fc_to_focal_plane(fc2, 0, xfp, yfp);
    BOOST_CHECK_CLOSE(xfp / 100, c.x, 1e-8);
    BOOST_CHECK_CLOSE(yfp / 100, c.y, 1e-8);
    FrameCoordinate fcr2 = cam.focal_plane_to_fc(0, xfp, yfp);
    BOOST_CHECK_SMALL(fcr2.line - fc2.line, 1e-8);
    BOOST_CHECK_SMALL(fcr2.sample - fc2.sample, 1e-8);
    // The principal point looks along the z axis
    ScLookVector slv0 = cam.sc_look_vector(FrameCoordinate(50.5, 100.5), 0);
    BOOST_CHECK_SMALL(slv0.look_vector[0], 1e-12);
    BOOST_CHECK_SMALL(slv0.look_vector[1], 1e-12);
    // Look vector is (x, y, focal length), not normalized
    BOOST_CHECK_CLOSE(slv0.look_vector[2], 100.0, 1e-10);
    // Version with derivative gives the same
    cam.add_identity_gradient();
    ScLookVectorWithDerivative slvd = cam.sc_look_vector_with_derivative(
        FrameCoordinateWithDerivative(fc2.line, fc2.sample), 0);
    for(std::size_t i = 0; i < 3; ++i)
      BOOST_CHECK_SMALL(slvd.look_vector[i].value() - slv.look_vector[i],
                        1e-12);
    FrameCoordinateWithDerivative fcd =
        cam.frame_coordinate_with_derivative(slvd, 0);
    BOOST_CHECK_SMALL(fcd.line.value() - fc2.line, 1e-8);
    BOOST_CHECK_SMALL(fcd.sample.value() - fc2.sample, 1e-8);
  }
}

BOOST_AUTO_TEST_CASE(rotation_to_spacecraft)
{
  // 90 degree rotation about z of frame_to_sc: camera x axis (line direction
  // when LINE_IS_X) goes to spacecraft y axis.
  QuaternionCamera cam(quat_rot_z(Constant::pi / 2), 100, 200, 0.01, 0.01,
                       100.0, FrameCoordinate(50.5, 100.5));
  ScLookVector slv = cam.sc_look_vector(FrameCoordinate(60.5, 100.5), 0);
  // 10 lines at 0.01 mm over 100 mm
  BOOST_CHECK_SMALL(slv.look_vector[0] / slv.look_vector[2], 1e-10);
  BOOST_CHECK_CLOSE(fabs(slv.look_vector[1] / slv.look_vector[2]), 0.001, 1e-6);
  BOOST_CHECK_SMALL(
      boost::math::abs(cam.frame_to_sc() - quat_rot_z(Constant::pi / 2)),
      1e-12);
  // Direction of dcs and sc look vectors are related by the rotation
  DcsLookVector dlv = cam.dcs_look_vector(FrameCoordinate(60.5, 100.5), 0);
  ScLookVector slv2 = cam.sc_look_vector(dlv);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(slv2.look_vector[i] - slv.look_vector[i], 1e-12);
  DcsLookVector dlv2 = cam.dcs_look_vector(slv);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(dlv2.look_vector[i] - dlv.look_vector[i], 1e-12);
  // Frame to spacecraft setter changes things
  cam.frame_to_sc(boost::math::quaternion<double>(1, 0, 0, 0));
  ScLookVector slv3 = cam.sc_look_vector(FrameCoordinate(60.5, 100.5), 0);
  BOOST_CHECK_CLOSE(fabs(slv3.look_vector[0] / slv3.look_vector[2]), 0.001,
                    1e-6);
  BOOST_CHECK_SMALL(slv3.look_vector[1] / slv3.look_vector[2], 1e-10);
}

BOOST_AUTO_TEST_CASE(accessors_and_setters)
{
  QuaternionCamera cam = make_cam(QuaternionCamera::LINE_IS_X,
                                  QuaternionCamera::INCREASE_IS_POSITIVE,
                                  QuaternionCamera::INCREASE_IS_POSITIVE);
  cam.focal_length(200.0);
  BOOST_CHECK_CLOSE(cam.focal_length(), 200.0, 1e-10);
  cam.focal_length_with_derivative(AutoDerivative<double>(150.0));
  BOOST_CHECK_CLOSE(cam.focal_length(), 150.0, 1e-10);
  BOOST_CHECK_CLOSE(cam.focal_length_with_derivative().value(), 150.0, 1e-10);
  cam.line_pitch(0.5);
  BOOST_CHECK_CLOSE(cam.line_pitch(), 0.5, 1e-10);
  cam.line_pitch_with_derivative(AutoDerivative<double>(0.25));
  BOOST_CHECK_CLOSE(cam.line_pitch_with_derivative().value(), 0.25, 1e-10);
  cam.sample_pitch(0.75);
  BOOST_CHECK_CLOSE(cam.sample_pitch(), 0.75, 1e-10);
  cam.sample_pitch_with_derivative(AutoDerivative<double>(0.125));
  BOOST_CHECK_CLOSE(cam.sample_pitch_with_derivative().value(), 0.125, 1e-10);
  cam.principal_point(0, FrameCoordinate(1.5, 2.5));
  BOOST_CHECK_CLOSE(cam.principal_point(0).line, 1.5, 1e-10);
  cam.principal_point_with_derivative(0,
                                      FrameCoordinateWithDerivative(3.5, 4.5));
  BOOST_CHECK_CLOSE(cam.principal_point_with_derivative(0).sample.value(), 4.5,
                    1e-10);
  BOOST_CHECK_THROW(cam.principal_point(1), Exception);
  BOOST_CHECK_THROW(cam.principal_point(-1), Exception);
  BOOST_CHECK_THROW(cam.number_line(1), Exception);
  BOOST_CHECK_THROW(cam.number_sample(1), Exception);
  cam.frame_convention(QuaternionCamera::LINE_IS_Y);
  BOOST_CHECK(cam.frame_convention() == QuaternionCamera::LINE_IS_Y);
  cam.line_direction(QuaternionCamera::INCREASE_IS_NEGATIVE);
  BOOST_CHECK(cam.line_direction() == QuaternionCamera::INCREASE_IS_NEGATIVE);
  cam.sample_direction(QuaternionCamera::INCREASE_IS_NEGATIVE);
  BOOST_CHECK(cam.sample_direction() == QuaternionCamera::INCREASE_IS_NEGATIVE);
  std::ostringstream os;
  os << cam;
  BOOST_CHECK(os.str().contains("QuaternionCamera"));
  BOOST_CHECK(os.str().contains("LINE_IS_Y"));
  BOOST_CHECK(os.str().contains("INCREASE_IS_NEGATIVE"));
}

BOOST_AUTO_TEST_CASE(angles_round_trip)
{
  QuaternionCamera cam(quat_rot("zyx", 0.1, 0.2, 0.3), 100, 200, 0.01, 0.01,
                       100.0, FrameCoordinate(50.5, 100.5));
  // euler is the angles we constructed the quaternion with (zyx)
  blitz::Array<double, 1> e = cam.euler();
  BOOST_CHECK_CLOSE(e(0), 0.1, 1e-8);
  BOOST_CHECK_CLOSE(e(1), 0.2, 1e-8);
  BOOST_CHECK_CLOSE(e(2), 0.3, 1e-8);
  blitz::Array<double, 1> e2(3);
  e2 = 0.01, -0.02, 0.03;
  cam.euler(e2);
  BOOST_CHECK_MATRIX_CLOSE_TOL(cam.euler(), e2, 1e-10);
  BOOST_CHECK_SMALL(
      boost::math::abs(cam.frame_to_sc() - quat_rot("zyx", 0.01, -0.02, 0.03)),
      1e-12);
  // ypr uses (yaw about x? see quat_rot "xyz" with ypr(1), ypr(2), ypr(0)), so
  // setting and getting should be consistent.
  blitz::Array<double, 1> y(3);
  y = 0.05, 0.06, -0.07;
  cam.ypr(y);
  BOOST_CHECK_MATRIX_CLOSE_TOL(cam.ypr(), y, 1e-10);
  BOOST_CHECK_SMALL(
      boost::math::abs(cam.frame_to_sc() - quat_rot("xyz", 0.06, -0.07, 0.05)),
      1e-12);
  // The with derivative versions
  cam.add_identity_gradient();
  blitz::Array<AutoDerivative<double>, 1> ya(3);
  ya = AutoDerivative<double>(0.01), AutoDerivative<double>(0.02),
  AutoDerivative<double>(0.03);
  cam.ypr_with_derivative(ya);
  blitz::Array<AutoDerivative<double>, 1> yb = cam.ypr_with_derivative();
  for(int i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(yb(i).value(), ya(i).value(), 1e-8);
  blitz::Array<AutoDerivative<double>, 1> ea(3);
  ea = AutoDerivative<double>(0.01), AutoDerivative<double>(0.02),
  AutoDerivative<double>(0.03);
  cam.euler_with_derivative(ea);
  blitz::Array<AutoDerivative<double>, 1> eb = cam.euler_with_derivative();
  for(int i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(eb(i).value(), ea(i).value(), 1e-8);
  ArrayAd<double, 1> eaa(3, 0);
  eaa(0) = 0.04;
  eaa(1) = 0.05;
  eaa(2) = 0.06;
  cam.euler_with_derivative(eaa);
  BOOST_CHECK_CLOSE(cam.euler()(1), 0.05, 1e-8);
  // Wrong sizes
  blitz::Array<double, 1> bad(2);
  bad = 1, 2;
  BOOST_CHECK_THROW(cam.ypr(bad), Exception);
  BOOST_CHECK_THROW(cam.euler(bad), Exception);
  blitz::Array<AutoDerivative<double>, 1> bada(2);
  bada = AutoDerivative<double>(1), AutoDerivative<double>(2);
  BOOST_CHECK_THROW(cam.ypr_with_derivative(bada), Exception);
  BOOST_CHECK_THROW(cam.euler_with_derivative(bada), Exception);
  ArrayAd<double, 1> badaa(2, 0);
  BOOST_CHECK_THROW(cam.euler_with_derivative(badaa), Exception);
}

BOOST_AUTO_TEST_CASE(parameters_and_mask)
{
  blitz::Array<bool, 1> mask(8);
  mask = true, false, true, false, true, false, true, false;
  QuaternionCamera cam(quat_rot("zyx", 0.1, 0.2, 0.3), 100, 200, 0.01, 0.02,
                       100.0, FrameCoordinate(50.5, 100.5),
                       QuaternionCamera::LINE_IS_X,
                       QuaternionCamera::INCREASE_IS_POSITIVE,
                       QuaternionCamera::INCREASE_IS_POSITIVE, mask);
  BOOST_CHECK(blitz::all(cam.parameter_mask() == mask));
  BOOST_CHECK(cam.fit_epsilon());
  BOOST_CHECK(!cam.fit_beta());
  BOOST_CHECK(cam.fit_delta());
  BOOST_CHECK(!cam.fit_line_pitch());
  BOOST_CHECK(cam.fit_sample_pitch());
  BOOST_CHECK(!cam.fit_focal_length());
  BOOST_CHECK(cam.fit_principal_point_line());
  BOOST_CHECK(!cam.fit_principal_point_sample());
  cam.fit_epsilon(false);
  cam.fit_beta(true);
  cam.fit_delta(false);
  cam.fit_line_pitch(true);
  cam.fit_sample_pitch(false);
  cam.fit_focal_length(true);
  cam.fit_principal_point_line(false);
  cam.fit_principal_point_sample(true);
  blitz::Array<bool, 1> mask2(8);
  mask2 = false, true, false, true, false, true, false, true;
  BOOST_CHECK(blitz::all(cam.parameter_mask() == mask2));
  BOOST_CHECK_THROW(cam.fit_principal_point_line(true, 1), Exception);
  // The getter for band 1 (through a const reference: on a non-const
  // camera, (1) is ambiguous with the setter taking a bool)
  const QuaternionCamera& ccam = cam;
  BOOST_CHECK_THROW(ccam.fit_principal_point_sample(1), Exception);
  // Parameter vector
  blitz::Array<double, 1> p = cam.parameter();
  BOOST_REQUIRE_EQUAL(p.rows(), 8);
  BOOST_CHECK_CLOSE(p(0), 0.1, 1e-8);
  BOOST_CHECK_CLOSE(p(3), 0.01, 1e-8);
  BOOST_CHECK_CLOSE(p(4), 0.02, 1e-8);
  BOOST_CHECK_CLOSE(p(5), 100.0, 1e-8);
  BOOST_CHECK_CLOSE(p(6), 50.5, 1e-8);
  BOOST_CHECK_CLOSE(p(7), 100.5, 1e-8);
  BOOST_CHECK_EQUAL(static_cast<int>(cam.parameter_name().size()), 8);
  blitz::Array<double, 1> p2(8);
  p2 = 0.2, 0.3, 0.4, 0.03, 0.04, 90.0, 51.5, 101.5;
  cam.parameter(p2);
  BOOST_CHECK_MATRIX_CLOSE_TOL(cam.parameter(), p2, 1e-9);
  BOOST_CHECK_CLOSE(cam.focal_length(), 90.0, 1e-10);
  BOOST_CHECK_CLOSE(cam.principal_point(0).sample, 101.5, 1e-10);
  blitz::Array<double, 1> bad(7);
  bad = 0;
  BOOST_CHECK_THROW(cam.parameter(bad), Exception);
  cam.add_identity_gradient();
  ArrayAd<double, 1> pd = cam.parameter_with_derivative();
  BOOST_CHECK_EQUAL(pd.rows(), 8);
  // Only the parameters that are fit get a gradient
  BOOST_CHECK_EQUAL(pd.number_variable(), 4);
  ArrayAd<double, 1> pd2(pd.copy());
  pd2(5) = 80.0;
  cam.parameter_with_derivative(pd2);
  BOOST_CHECK_CLOSE(cam.focal_length(), 80.0, 1e-10);
  ArrayAd<double, 1> badad(7, 0);
  BOOST_CHECK_THROW(cam.parameter_with_derivative(badad), Exception);
  // Mask that is too short is extended to all true
  blitz::Array<bool, 1> shortmask(3);
  shortmask = false, false, false;
  QuaternionCamera cam2(quat_rot("zyx", 0.1, 0.2, 0.3), 100, 200, 0.01, 0.02,
                        100.0, FrameCoordinate(50.5, 100.5),
                        QuaternionCamera::LINE_IS_X,
                        QuaternionCamera::INCREASE_IS_POSITIVE,
                        QuaternionCamera::INCREASE_IS_POSITIVE, shortmask);
  BOOST_CHECK_EQUAL(cam2.parameter_mask().rows(), 8);
  BOOST_CHECK(blitz::all(cam2.parameter_mask()));
}

BOOST_AUTO_TEST_SUITE_END()
