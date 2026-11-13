#include "unit_test_support.h"
#include "auto_derivative.h"
#include "geocal_quaternion.h"    
#include "constant.h"
#include "geocal_autoderivative_quaternion.h"
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(geocal_quaternion, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  boost::math::quaternion<double> q(-0.3087939999536268,    
				    -0.8376664361461180,     
				    0.3189198092995629,    
				    -0.3182001926197278);
  Array<double, 2> m = quaternion_to_matrix(q);
  boost::math::quaternion<double> q2 = matrix_to_quaternion(m);
  BOOST_CHECK(l1(q - q2) < 1e-8);
  // Shuffle the largest value around the quaternion, so we try all
  // branches in matrix_to_quaternion.
  q = boost::math::quaternion<double>(-0.8376664361461180,     
				      -0.3087939999536268,    
				      0.3189198092995629,    
				      -0.3182001926197278);
  m = quaternion_to_matrix(q);
  q2 = matrix_to_quaternion(m);
  BOOST_CHECK(l1(q - q2) < 1e-8);
  q = boost::math::quaternion<double>(-0.3087939999536268,    
				      0.3189198092995629,    
				      -0.8376664361461180,     
				      -0.3182001926197278);
  m = quaternion_to_matrix(q);
  q2 = matrix_to_quaternion(m);
  BOOST_CHECK(l1(q - q2) < 1e-8);
  q = boost::math::quaternion<double>(-0.3087939999536268,    
				      0.3189198092995629,    
				      -0.3182001926197278,
				      -0.8376664361461180);
  m = quaternion_to_matrix(q);
  q2 = matrix_to_quaternion(m);
  BOOST_CHECK(l1(q - q2) < 1e-8);
}

BOOST_AUTO_TEST_CASE(quat_to_ypr_test)
{
  boost::math::quaternion<double> q = quat_rot("xyz", 
					       1 * Constant::deg_to_rad, 
					       2 * Constant::deg_to_rad, 
					       3 * Constant::deg_to_rad);
  double yaw, pitch, roll;
  quat_to_ypr(q, yaw, pitch, roll);
  BOOST_CHECK_CLOSE(pitch * Constant::rad_to_deg, 1, 1e-8);
  BOOST_CHECK_CLOSE(roll * Constant::rad_to_deg, 2, 1e-8);
  BOOST_CHECK_CLOSE(yaw * Constant::rad_to_deg, 3, 1e-8);
}

BOOST_AUTO_TEST_CASE(quat_to_euler_test)
{
  boost::math::quaternion<double> q = quat_rot("zyx", 
					       1 * Constant::deg_to_rad, 
					       2 * Constant::deg_to_rad, 
					       3 * Constant::deg_to_rad);
  double epsilon, beta, delta;
  quat_to_euler(q, epsilon, beta, delta);
  BOOST_CHECK_CLOSE(epsilon * Constant::rad_to_deg, 1, 1e-8);
  BOOST_CHECK_CLOSE(beta * Constant::rad_to_deg, 2, 1e-8);
  BOOST_CHECK_CLOSE(delta * Constant::rad_to_deg, 3, 1e-8);
}

BOOST_AUTO_TEST_CASE(determine_quat_rot_test)
{
  boost::array<double, 3> v1 = {{1,2,3}};
  boost::array<double, 3> v2 = {{4,5,6}};
  normalize(v1);
  normalize(v2);
  boost::math::quaternion<double> q = determine_quat_rot(v1, v2);
  boost::math::quaternion<double> v1_q(0, v1[0], v1[1], v1[2]);
  boost::math::quaternion<double> v2_q = q * v1_q * conj(q);
  boost::array<double, 3> v2_c = {{v2_q.R_component_2(),
				   v2_q.R_component_3(),
				   v2_q.R_component_4()}};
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
    std::cerr << q3 << "\n"
	      << quaternion_delta_angle(q1, q3) << "\n";
  BOOST_CHECK(quaternion_delta_angle(q1, q3) < 0.02);
}

// Value and derivatives of the AutoDerivative version of
// interpolate_quaternion_rotation against finite differences, for nearly
// equal quaternions (the small angle branch, which wasn't a unit quaternion)
// and larger rotations.
namespace {
boost::math::quaternion<AutoDerivative<double> >
interp_ad(const blitz::Array<double, 1>& X, bool With_grad)
{
  std::vector<AutoDerivative<double> > x;
  for(int i = 0; i < X.rows(); ++i)
    x.push_back(With_grad ? AutoDerivative<double>(X(i), i, X.rows()) :
                AutoDerivative<double>(X(i)));
  boost::math::quaternion<AutoDerivative<double> > q1 =
    quat_rot("zyx", x[0], x[1], x[2]);
  boost::math::quaternion<AutoDerivative<double> > q2 =
    quat_rot("zyx", x[3], x[4], x[5]);
  return interpolate_quaternion_rotation(q1, q2, x[6], 3.0);
}
double comp(const boost::math::quaternion<AutoDerivative<double> >& Q,
            int C, int Deriv = -1)
{
  AutoDerivative<double> v = (C == 0 ? Q.R_component_1() :
                              C == 1 ? Q.R_component_2() :
                              C == 2 ? Q.R_component_3() :
                              Q.R_component_4());
  return Deriv < 0 ? v.value() : v.gradient()(Deriv);
}
}

BOOST_AUTO_TEST_CASE(interpolate_quaternion_rotation_derivative)
{
  double deltas[] = {0.0, 1e-10, 0.004, 0.5};
  for(double delta : deltas) {
    blitz::Array<double, 1> x(7);
    x = 0.3, 0.2, 0.1, 0.3 + delta, 0.2 - delta / 2, 0.1 + delta / 3, 1.2;
    boost::math::quaternion<AutoDerivative<double> > q = interp_ad(x, true);
    boost::math::quaternion<double> qd =
      interpolate_quaternion_rotation(quat_rot("zyx", x(0), x(1), x(2)),
                                      quat_rot("zyx", x(3), x(4), x(5)),
                                      x(6), 3.0);
    BOOST_CHECK_SMALL(quaternion_delta_angle(value(q), qd), 1e-10);
    BOOST_CHECK_CLOSE(norm(value(q)), 1.0, 1e-8);
    double eps = 1e-5;
    for(int i = 0; i < 7; ++i) {
      blitz::Array<double, 1> xp(x.copy()), xm(x.copy());
      xp(i) += eps;
      xm(i) -= eps;
      boost::math::quaternion<AutoDerivative<double> > qp = interp_ad(xp, false);
      boost::math::quaternion<AutoDerivative<double> > qm = interp_ad(xm, false);
      for(int c = 0; c < 4; ++c) {
        double fd = (comp(qp, c) - comp(qm, c)) / (2 * eps);
        BOOST_CHECK_MESSAGE(fabs(fd - comp(q, c, i)) < 1e-6,
                            "delta " << delta << " variable " << i
                            << " component " << c << ": " << comp(q, c, i)
                            << " vs " << fd);
      }
    }
  }
}

BOOST_AUTO_TEST_SUITE_END()

