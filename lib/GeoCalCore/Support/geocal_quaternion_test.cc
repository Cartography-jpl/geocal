#include "unit_test_support.h"
#include "auto_derivative.h"
#include "geocal_quaternion.h"
#include "constant.h"
#include "geocal_autoderivative_quaternion.h"
#include "derivative_test_support.h"
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(geocal_quaternion, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  boost::math::quaternion<double> q(-0.3087939999536268, -0.8376664361461180,
                                    0.3189198092995629, -0.3182001926197278);
  Array<double, 2> m = quaternion_to_matrix(q);
  boost::math::quaternion<double> q2 = matrix_to_quaternion(m);
  BOOST_CHECK(l1(q - q2) < 1e-8);
  // Shuffle the largest value around the quaternion, so we try all
  // branches in matrix_to_quaternion.
  q = boost::math::quaternion<double>(-0.8376664361461180, -0.3087939999536268,
                                      0.3189198092995629, -0.3182001926197278);
  m = quaternion_to_matrix(q);
  q2 = matrix_to_quaternion(m);
  BOOST_CHECK(l1(q - q2) < 1e-8);
  q = boost::math::quaternion<double>(-0.3087939999536268, 0.3189198092995629,
                                      -0.8376664361461180, -0.3182001926197278);
  m = quaternion_to_matrix(q);
  q2 = matrix_to_quaternion(m);
  BOOST_CHECK(l1(q - q2) < 1e-8);
  q = boost::math::quaternion<double>(-0.3087939999536268, 0.3189198092995629,
                                      -0.3182001926197278, -0.8376664361461180);
  m = quaternion_to_matrix(q);
  q2 = matrix_to_quaternion(m);
  BOOST_CHECK(l1(q - q2) < 1e-8);
}

BOOST_AUTO_TEST_CASE(quat_to_ypr_test)
{
  boost::math::quaternion<double> q =
      quat_rot("xyz", 1 * Constant::deg_to_rad, 2 * Constant::deg_to_rad,
               3 * Constant::deg_to_rad);
  double yaw, pitch, roll;
  quat_to_ypr(q, yaw, pitch, roll);
  BOOST_CHECK_CLOSE(pitch * Constant::rad_to_deg, 1, 1e-8);
  BOOST_CHECK_CLOSE(roll * Constant::rad_to_deg, 2, 1e-8);
  BOOST_CHECK_CLOSE(yaw * Constant::rad_to_deg, 3, 1e-8);
}

BOOST_AUTO_TEST_CASE(quat_to_euler_test)
{
  boost::math::quaternion<double> q =
      quat_rot("zyx", 1 * Constant::deg_to_rad, 2 * Constant::deg_to_rad,
               3 * Constant::deg_to_rad);
  double epsilon, beta, delta;
  quat_to_euler(q, epsilon, beta, delta);
  BOOST_CHECK_CLOSE(epsilon * Constant::rad_to_deg, 1, 1e-8);
  BOOST_CHECK_CLOSE(beta * Constant::rad_to_deg, 2, 1e-8);
  BOOST_CHECK_CLOSE(delta * Constant::rad_to_deg, 3, 1e-8);
}

BOOST_AUTO_TEST_CASE(quat_to_euler_constant_component)
{
  // Finding 151: a rotation about z only gives delta's atan2 a constant
  // operand (a segmentation fault)
  boost::math::quaternion<AutoDerivative<double>> q =
      quat_rot_z(AutoDerivative<double>(0.3, 0, 1));
  AutoDerivative<double> epsilon, beta, delta;
  quat_to_euler(q, epsilon, beta, delta);
  BOOST_CHECK_CLOSE(epsilon.value(), 0.3, 1e-10);
  BOOST_CHECK_CLOSE(epsilon.gradient()(0), 1.0, 1e-10);
  BOOST_CHECK_SMALL(beta.value(), 1e-12);
  BOOST_CHECK_SMALL(delta.value(), 1e-12);
}

BOOST_AUTO_TEST_CASE(determine_quat_rot_test)
{
  std::array<double, 3> v1 = {{1, 2, 3}};
  std::array<double, 3> v2 = {{4, 5, 6}};
  normalize(v1);
  normalize(v2);
  boost::math::quaternion<double> q = determine_quat_rot(v1, v2);
  boost::math::quaternion<double> v1_q(0, v1[0], v1[1], v1[2]);
  boost::math::quaternion<double> v2_q = q * v1_q * conj(q);
  std::array<double, 3> v2_c = {
      {v2_q.R_component_2(), v2_q.R_component_3(), v2_q.R_component_4()}};
  for(int i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(v2_c[0], v2[0], 1e-4);
}

BOOST_AUTO_TEST_CASE(sign_change_test)
{
  boost::math::quaternion<double> q1(0.0007963267107332633, 0.0, 0.0,
                                     0.9999996829318346);
  boost::math::quaternion<double> q2(0.009203543268808336, 0.0, 0.0,
                                     -0.9999576464987401);
  boost::math::quaternion<double> q3 =
      interpolate_quaternion_rotation(q1, q2, 0.5, 1.0);
  if(false)
    std::cerr << q3 << "\n" << quaternion_delta_angle(q1, q3) << "\n";
  BOOST_CHECK(quaternion_delta_angle(q1, q3) < 0.02);
}

BOOST_AUTO_TEST_CASE(quat_rot_axes)
{
  // Active rotation by 90 degrees about each axis. Rotating the x axis
  // vector (as a pure quaternion) about z gives y, about y gives -z, and
  // so on.
  double a = Constant::pi / 2;
  auto rotate = [](const boost::math::quaternion<double>& q, double x, double y,
                   double z) {
    boost::math::quaternion<double> v(0, x, y, z);
    boost::math::quaternion<double> r = q * v * conj(q);
    return std::vector<double>{r.R_component_2(), r.R_component_3(),
                               r.R_component_4()};
  };
  // Use the single character and
  // the digit and upper case aliases and check they agree
  for(std::string axes : {"1xX", "2yY", "3zZ"}) {
    boost::math::quaternion<double> q0 = quat_rot(std::string(1, axes[0]), a);
    for(char c : axes) {
      boost::math::quaternion<double> q = quat_rot(std::string(1, c), a);
      BOOST_CHECK(l1(q - q0) < 1e-12);
    }
  }
  boost::math::quaternion<double> qx = quat_rot_x(a);
  boost::math::quaternion<double> qy = quat_rot_y(a);
  boost::math::quaternion<double> qz = quat_rot_z(a);
  // Each rotation leaves its own axis alone
  std::vector<double> r = rotate(qx, 1, 0, 0);
  BOOST_CHECK_SMALL(r[0] - 1, 1e-12);
  BOOST_CHECK_SMALL(r[1], 1e-12);
  r = rotate(qy, 0, 1, 0);
  BOOST_CHECK_SMALL(r[1] - 1, 1e-12);
  r = rotate(qz, 0, 0, 1);
  BOOST_CHECK_SMALL(r[2] - 1, 1e-12);
  // And moves the others by 90 degrees: unit vector length stays 1 and the
  // result is perpendicular to the starting vector
  r = rotate(qz, 1, 0, 0);
  BOOST_CHECK_SMALL(r[0], 1e-12);
  BOOST_CHECK_SMALL(fabs(r[1]) - 1, 1e-12);
  r = rotate(qx, 0, 1, 0);
  BOOST_CHECK_SMALL(fabs(r[2]) - 1, 1e-12);
  r = rotate(qy, 0, 0, 1);
  BOOST_CHECK_SMALL(fabs(r[0]) - 1, 1e-12);
  // Bad axis character
  BOOST_CHECK_THROW(quat_rot("q", a), Exception);
  BOOST_CHECK_THROW(quat_rot("4", a), Exception);
}

BOOST_AUTO_TEST_CASE(quat_rot_strings)
{
  // The multi axis versions are products of the single ones, for 1 to 7
  // axis, and they check the string length.
  double a1 = 0.1, a2 = 0.2, a3 = 0.3, a4 = 0.4, a5 = 0.5, a6 = 0.6, a7 = 0.7;
  boost::math::quaternion<double> x = quat_rot_x(a1), y = quat_rot_y(a2),
                                  z = quat_rot_z(a3);
  BOOST_CHECK(l1(quat_rot("x", a1) - quat_rot_x(a1)) < 1e-14);
  BOOST_CHECK(l1(quat_rot("xy", a1, a2) - x * y) < 1e-14);
  BOOST_CHECK(l1(quat_rot("xyz", a1, a2, a3) - x * y * z) < 1e-14);
  boost::math::quaternion<double> q4 = quat_rot_z(a4);
  BOOST_CHECK(l1(quat_rot("xyzz", a1, a2, a3, a4) - x * y * z * q4) < 1e-14);
  boost::math::quaternion<double> q5 = quat_rot_y(a5);
  BOOST_CHECK(l1(quat_rot("xyzzy", a1, a2, a3, a4, a5) - x * y * z * q4 * q5) <
              1e-14);
  boost::math::quaternion<double> q6 = quat_rot_x(a6);
  BOOST_CHECK(l1(quat_rot("xyzzyx", a1, a2, a3, a4, a5, a6) -
                 x * y * z * q4 * q5 * q6) < 1e-14);
  boost::math::quaternion<double> q7 = quat_rot_z(a7);
  BOOST_CHECK(l1(quat_rot("xyzzyxz", a1, a2, a3, a4, a5, a6, a7) -
                 x * y * z * q4 * q5 * q6 * q7) < 1e-14);
  BOOST_CHECK_THROW(quat_rot("xx", a1), Exception);
  BOOST_CHECK_THROW(quat_rot("x", a1, a2), Exception);
  BOOST_CHECK_THROW(quat_rot("xyz", a1, a2), Exception);
  BOOST_CHECK_THROW(quat_rot("xy", a1, a2, a3), Exception);
  BOOST_CHECK_THROW(quat_rot("xyzz", a1, a2, a3), Exception);
  BOOST_CHECK_THROW(quat_rot("xyz", a1, a2, a3, a4), Exception);
  BOOST_CHECK_THROW(quat_rot("xyzzy", a1, a2, a3, a4), Exception);
  BOOST_CHECK_THROW(quat_rot("xyzz", a1, a2, a3, a4, a5), Exception);
  BOOST_CHECK_THROW(quat_rot("xyzzyx", a1, a2, a3, a4, a5), Exception);
  BOOST_CHECK_THROW(quat_rot("xyzzy", a1, a2, a3, a4, a5, a6), Exception);
  BOOST_CHECK_THROW(quat_rot("xyzzyxz", a1, a2, a3, a4, a5, a6), Exception);
  BOOST_CHECK_THROW(quat_rot("xyzzyx", a1, a2, a3, a4, a5, a6, a7), Exception);
}

BOOST_AUTO_TEST_CASE(matrix_conversion_variants)
{
  // Rotations of 180 degrees have trace -1, so go through each of the
  // non-trace branches of matrix_to_quaternion; test both the blitz
  // array and plain C array versions. The rotation of the quaternion is
  // the same for q and -q, so compare the matrices.
  std::vector<boost::math::quaternion<double>> qs;
  qs.push_back(quat_rot_x(Constant::pi));
  qs.push_back(quat_rot_y(Constant::pi));
  qs.push_back(quat_rot_z(Constant::pi));
  qs.push_back(quat_rot("xyz", 0.3, 0.2, 0.1));
  qs.push_back(quat_rot("zyx", 1.0, -2.0, 0.5));
  for(const auto& q : qs) {
    Array<double, 2> m = quaternion_to_matrix(q);
    boost::math::quaternion<double> q1 = matrix_to_quaternion(m);
    Array<double, 2> m1 = quaternion_to_matrix(q1);
    BOOST_CHECK(max(abs(m - m1)) < 1e-10);
    Matrix<double, 3> mc{};
    for(std::size_t i = 0; i < 3; ++i)
      for(std::size_t j = 0; j < 3; ++j)
        mc[i][j] = m(static_cast<int>(i), static_cast<int>(j));
    boost::math::quaternion<double> q2 = matrix_to_quaternion(mc);
    Array<double, 2> m2 = quaternion_to_matrix(q2);
    BOOST_CHECK(max(abs(m - m2)) < 1e-10);
  }
  Array<double, 2> bad(2, 3);
  bad = 0;
  BOOST_CHECK_THROW(matrix_to_quaternion(bad), Exception);
}

BOOST_AUTO_TEST_CASE(array_conversion)
{
  boost::math::quaternion<double> q(0.1, 0.2, 0.3, 0.4);
  Array<double, 1> a = quaternion_to_array(q);
  BOOST_CHECK_EQUAL(a.rows(), 4);
  BOOST_CHECK_EQUAL(a(0), 0.1);
  BOOST_CHECK_EQUAL(a(3), 0.4);
  BOOST_CHECK(l1(array_to_quaternion(a) - q) < 1e-15);
  Array<double, 1> bad(3);
  bad = 1, 2, 3;
  BOOST_CHECK_THROW(array_to_quaternion(bad), Exception);
}

// Derivative of the AutoDerivative version of
// interpolate_quaternion_rotation with respect to both quaternions and the
// time offset, for a small and a large rotation between the two.
BOOST_AUTO_TEST_CASE(interpolate_quaternion_rotation_derivative)
{
  for(double delta : {0.0, 1e-10, 0.004, 0.5}) {
    for(int comp = 0; comp < 4; ++comp) {
      ScalarAdFunction f =
          [comp](const std::vector<AutoDerivative<double>>& x) {
            boost::math::quaternion<AutoDerivative<double>> q1 =
                quat_rot("zyx", x[0], x[1], x[2]);
            boost::math::quaternion<AutoDerivative<double>> q2 =
                quat_rot("zyx", x[3], x[4], x[5]);
            boost::math::quaternion<AutoDerivative<double>> q =
                interpolate_quaternion_rotation(q1, q2, x[6], 3.0);
            switch(comp) {
            case 0:
              return q.R_component_1();
            case 1:
              return q.R_component_2();
            case 2:
              return q.R_component_3();
            default:
              return q.R_component_4();
            }
          };
      check_derivative(
          f,
          {0.3, 0.2, 0.1, 0.3 + delta, 0.2 - delta / 2, 0.1 + delta / 3, 1.2},
          1e-5, 1e-7,
          "delta " + std::to_string(delta) + " component " +
              std::to_string(comp));
    }
  }
}

BOOST_AUTO_TEST_SUITE_END()
