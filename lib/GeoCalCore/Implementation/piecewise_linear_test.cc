#include "unit_test_support.h"
#include "piecewise_linear.h"
#include <sstream>

using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(piecewise_linear, GlobalFixture)
BOOST_AUTO_TEST_CASE(basic)
{
  Array<Time, 1> x(7);
  x = Time::time_pgs(10), Time::time_pgs(15), Time::time_pgs(20),
  Time::time_pgs(25), Time::time_pgs(35), Time::time_pgs(40),
  Time::time_pgs(45);
  Array<int, 1> t(7 - 1);
  t = PiecewiseLinear::CONSTANT, PiecewiseLinear::LINEAR,
  PiecewiseLinear::LINEAR, PiecewiseLinear::CONSTANT, PiecewiseLinear::CONSTANT,
  PiecewiseLinear::LINEAR_TO_ZERO;
  Array<double, 1> p(3);
  p = 1, 2, 3;
  PiecewiseLinear s(x, p, t);
  BOOST_CHECK_CLOSE(s.value(x(0)), p(0), 1e-4);
  BOOST_CHECK_CLOSE(s.value(x(1)), p(0), 1e-4);
  BOOST_CHECK_CLOSE(s.value(x(2)), p(1), 1e-4);
  BOOST_CHECK_CLOSE(s.value(x(3)), p(2), 1e-4);
  BOOST_CHECK_CLOSE(s.value(x(5)), p(2), 1e-4);
  BOOST_CHECK_CLOSE(s.value(x(6)), 0.0, 1e-4);
}

namespace {
// Standard function used in the tests below: x = 10, 15, 20, 25, 35, 40, 45
// with segment types C, L, L, C, C, LZ and parameters (1, 2, 3). So y values
// at the x points are 1, 1, 2, 3, 3, 3, 0.
PiecewiseLinear make_pl()
{
  Array<Time, 1> x(7);
  x = Time::time_pgs(10), Time::time_pgs(15), Time::time_pgs(20),
  Time::time_pgs(25), Time::time_pgs(35), Time::time_pgs(40),
  Time::time_pgs(45);
  Array<int, 1> t(6);
  t = PiecewiseLinear::CONSTANT, PiecewiseLinear::LINEAR,
  PiecewiseLinear::LINEAR, PiecewiseLinear::CONSTANT, PiecewiseLinear::CONSTANT,
  PiecewiseLinear::LINEAR_TO_ZERO;
  Array<double, 1> p(3);
  p = 1, 2, 3;
  return PiecewiseLinear(x, p, t);
}
}

BOOST_AUTO_TEST_CASE(interpolation)
{
  PiecewiseLinear s = make_pl();
  // Hand calculation between the points
  BOOST_CHECK_CLOSE(s.value(Time::time_pgs(12)), 1.0, 1e-8);
  BOOST_CHECK_CLOSE(s.value(Time::time_pgs(17.5)), 1.5, 1e-8);
  BOOST_CHECK_CLOSE(s.value(Time::time_pgs(16)), 1.2, 1e-8);
  BOOST_CHECK_CLOSE(s.value(Time::time_pgs(22.5)), 2.5, 1e-8);
  BOOST_CHECK_CLOSE(s.value(Time::time_pgs(30)), 3.0, 1e-8);
  BOOST_CHECK_CLOSE(s.value(Time::time_pgs(37)), 3.0, 1e-8);
  BOOST_CHECK_CLOSE(s.value(Time::time_pgs(42.5)), 1.5, 1e-8);
  // Outside the range the end values are used
  BOOST_CHECK_CLOSE(s.value(Time::time_pgs(0)), 1.0, 1e-8);
  BOOST_CHECK_SMALL(s.value(Time::time_pgs(100)), 1e-12);
}

BOOST_AUTO_TEST_CASE(parameters)
{
  PiecewiseLinear s = make_pl();
  Array<double, 1> p = s.parameter();
  BOOST_REQUIRE_EQUAL(p.rows(), 3);
  BOOST_CHECK_CLOSE(p(0), 1.0, 1e-8);
  BOOST_CHECK_CLOSE(p(1), 2.0, 1e-8);
  BOOST_CHECK_CLOSE(p(2), 3.0, 1e-8);
  Array<double, 1> p2(3);
  p2 = 4, 6, 8;
  s.parameter(p2);
  // y at x points is now 4, 4, 6, 8, 8, 8, 0
  BOOST_CHECK_CLOSE(s.value(Time::time_pgs(12)), 4.0, 1e-8);
  BOOST_CHECK_CLOSE(s.value(Time::time_pgs(17.5)), 5.0, 1e-8);
  BOOST_CHECK_CLOSE(s.value(Time::time_pgs(22.5)), 7.0, 1e-8);
  BOOST_CHECK_CLOSE(s.value(Time::time_pgs(42.5)), 4.0, 1e-8);
  Array<double, 1> p3 = s.parameter();
  BOOST_CHECK_MATRIX_CLOSE(p3, p2);
  // Mask, default is all parameters fit
  Array<bool, 1> pm = s.parameter_mask();
  BOOST_REQUIRE_EQUAL(pm.rows(), 3);
  BOOST_CHECK(pm(0) && pm(1) && pm(2));
  Array<bool, 1> pm2(3);
  pm2 = true, false, true;
  s.parameter_mask(pm2);
  Array<double, 1> psub = s.parameter_subset();
  BOOST_REQUIRE_EQUAL(psub.rows(), 2);
  BOOST_CHECK_CLOSE(psub(0), 4.0, 1e-8);
  BOOST_CHECK_CLOSE(psub(1), 8.0, 1e-8);
}

BOOST_AUTO_TEST_CASE(derivative)
{
  PiecewiseLinear s = make_pl();
  s.add_identity_gradient();
  // value = y1 + (y2 - y1) * 0.5, with y1 = p0, y2 = p1
  AutoDerivative<double> v =
      s.value_with_derivative(TimeWithDerivative(Time::time_pgs(17.5)));
  BOOST_CHECK_CLOSE(v.value(), 1.5, 1e-8);
  BOOST_REQUIRE_EQUAL(v.gradient().rows(), 3);
  BOOST_CHECK_CLOSE(v.gradient()(0), 0.5, 1e-8);
  BOOST_CHECK_CLOSE(v.gradient()(1), 0.5, 1e-8);
  BOOST_CHECK_SMALL(v.gradient()(2), 1e-12);
  // Between p1 and p2 at 3/4
  v = s.value_with_derivative(TimeWithDerivative(Time::time_pgs(23.75)));
  BOOST_CHECK_CLOSE(v.value(), 2.75, 1e-8);
  BOOST_CHECK_SMALL(v.gradient()(0), 1e-12);
  BOOST_CHECK_CLOSE(v.gradient()(1), 0.25, 1e-8);
  BOOST_CHECK_CLOSE(v.gradient()(2), 0.75, 1e-8);
  // In a constant segment equal to p2
  v = s.value_with_derivative(TimeWithDerivative(Time::time_pgs(30)));
  BOOST_CHECK_CLOSE(v.value(), 3.0, 1e-8);
  BOOST_CHECK_CLOSE(v.gradient()(2), 1.0, 1e-8);
  // Linear to zero: p2 * 0.5
  v = s.value_with_derivative(TimeWithDerivative(Time::time_pgs(42.5)));
  BOOST_CHECK_CLOSE(v.value(), 1.5, 1e-8);
  BOOST_CHECK_CLOSE(v.gradient()(2), 0.5, 1e-8);
  BOOST_CHECK_SMALL(v.gradient()(0), 1e-12);
  // Before and after the function the end values, constants
  v = s.value_with_derivative(TimeWithDerivative(Time::time_pgs(0)));
  BOOST_CHECK_CLOSE(v.value(), 1.0, 1e-8);
  v = s.value_with_derivative(TimeWithDerivative(Time::time_pgs(100)));
  BOOST_CHECK_SMALL(v.value(), 1e-12);
  // The parameter_with_derivative round trips
  ArrayAd<double, 1> pad = s.parameter_with_derivative();
  BOOST_CHECK_EQUAL(pad.rows(), 3);
  BOOST_CHECK_EQUAL(pad.number_variable(), 3);
}

BOOST_AUTO_TEST_CASE(time_derivative)
{
  // Derivative with respect to time is the slope of the segment. The time
  // is variable 2 of 3, sharing slot 2 with the third parameter, so the
  // gradient there is the sum of the two effects.
  PiecewiseLinear s = make_pl();
  s.add_identity_gradient();
  AutoDerivative<double> t(17.5, 2, 3);
  AutoDerivative<double> v =
      s.value_with_derivative(TimeWithDerivative::time_pgs(t));
  BOOST_CHECK_CLOSE(v.value(), 1.5, 1e-8);
  BOOST_CHECK_CLOSE(v.gradient()(0), 0.5, 1e-8);
  BOOST_CHECK_CLOSE(v.gradient()(1), 0.5, 1e-8);
  // 0 from the parameter, slope (2 - 1) / 5 = 0.2 from time
  BOOST_CHECK_CLOSE(v.gradient()(2), 0.2, 1e-6);
  // Linear to zero segment: slope (0 - 3) / 5 = -0.6, plus 0.5 from p2
  AutoDerivative<double> t2(42.5, 2, 3);
  v = s.value_with_derivative(TimeWithDerivative::time_pgs(t2));
  BOOST_CHECK_CLOSE(v.gradient()(2), 0.5 - 0.6, 1e-6);
  // Constant segment: only the parameter
  AutoDerivative<double> t3(30, 2, 3);
  v = s.value_with_derivative(TimeWithDerivative::time_pgs(t3));
  BOOST_CHECK_CLOSE(v.gradient()(2), 1.0, 1e-8);
}

// The parameters have no gradient (no add_identity_gradient), but the time
// does. The result has the time derivative only, in every kind of segment,
// and at and outside the ends.
BOOST_AUTO_TEST_CASE(time_derivative_without_parameter_gradient)
{
  PiecewiseLinear s = make_pl();
  for(double tv : {5.0, 12.5, 17.5, 30.0, 42.5, 50.0}) {
    AutoDerivative<double> t(tv, 0, 1);
    AutoDerivative<double> v =
        s.value_with_derivative(TimeWithDerivative::time_pgs(t));
    BOOST_CHECK_CLOSE(v.value(), s.value(Time::time_pgs(tv)), 1e-8);
    double slope = 0;
    if(tv == 17.5)
      slope = (2.0 - 1.0) / 5;
    if(tv == 42.5)
      slope = (0.0 - 3.0) / 5;
    if(slope != 0) {
      BOOST_REQUIRE_EQUAL(v.number_variable(), 1);
      BOOST_CHECK_CLOSE(v.gradient()(0), slope, 1e-6);
    } else {
      BOOST_CHECK(v.is_constant() || v.gradient()(0) == 0);
    }
  }
}

BOOST_AUTO_TEST_CASE(vector_constructor_and_print)
{
  std::vector<Time> x;
  x.push_back(Time::time_pgs(10));
  x.push_back(Time::time_pgs(20));
  x.push_back(Time::time_pgs(30));
  Array<int, 1> t(2);
  t = PiecewiseLinear::LINEAR, PiecewiseLinear::LINEAR_TO_ZERO;
  PiecewiseLinear s(x, t);
  // 2 linear segments gives 3 parameters, all zero to start
  BOOST_REQUIRE_EQUAL(s.parameter().rows(), 2);
  BOOST_CHECK_SMALL(s.value(Time::time_pgs(15)), 1e-12);
  Array<double, 1> p(2);
  p = 2, 4;
  s.parameter(p);
  BOOST_CHECK_CLOSE(s.value(Time::time_pgs(15)), 3.0, 1e-8);
  BOOST_CHECK_CLOSE(s.value(Time::time_pgs(25)), 2.0, 1e-8);
  PiecewiseLinear copy(s);
  BOOST_CHECK_CLOSE(copy.value(Time::time_pgs(25)), 2.0, 1e-8);
  std::ostringstream os;
  os << s;
  BOOST_CHECK(os.str().contains("PiecewiseLinear"));
  BOOST_CHECK(os.str().contains("LZ"));
}

BOOST_AUTO_TEST_CASE(failures)
{
  Array<Time, 1> x(3);
  x = Time::time_pgs(10), Time::time_pgs(20), Time::time_pgs(30);
  Array<int, 1> t(2);
  t = PiecewiseLinear::LINEAR, PiecewiseLinear::CONSTANT;
  Array<double, 1> p(2);
  p = 1, 2;
  BOOST_CHECK_NO_THROW(PiecewiseLinear(x, p, t));
  // T has the wrong size
  Array<int, 1> tbad(3);
  tbad = PiecewiseLinear::LINEAR, PiecewiseLinear::CONSTANT,
  PiecewiseLinear::CONSTANT;
  BOOST_CHECK_THROW(PiecewiseLinear(x, p, tbad), Exception);
  // Y has the wrong size (should be 1 + number of LINEAR)
  Array<double, 1> pbad(3);
  pbad = 1, 2, 3;
  BOOST_CHECK_THROW(PiecewiseLinear(x, pbad, t), Exception);
  // X not sorted
  Array<Time, 1> xbad(3);
  xbad = Time::time_pgs(10), Time::time_pgs(30), Time::time_pgs(20);
  BOOST_CHECK_THROW(PiecewiseLinear(xbad, p, t), Exception);
  std::vector<Time> xv(xbad.begin(), xbad.end());
  BOOST_CHECK_THROW(PiecewiseLinear(xv, t), Exception);
  std::vector<Time> xv2(x.begin(), x.end());
  BOOST_CHECK_THROW(PiecewiseLinear(xv2, tbad), Exception);
  // Parameters and mask of the wrong size
  PiecewiseLinear s(x, p, t);
  BOOST_CHECK_THROW(s.parameter(pbad), Exception);
  Array<bool, 1> pm(3);
  pm = true;
  BOOST_CHECK_THROW(s.parameter_mask(pm), Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  Array<Time, 1> x(7);
  x = Time::time_pgs(10), Time::time_pgs(15), Time::time_pgs(20),
  Time::time_pgs(25), Time::time_pgs(35), Time::time_pgs(40),
  Time::time_pgs(45);
  Array<int, 1> t(7 - 1);
  t = PiecewiseLinear::CONSTANT, PiecewiseLinear::LINEAR,
  PiecewiseLinear::LINEAR, PiecewiseLinear::CONSTANT, PiecewiseLinear::CONSTANT,
  PiecewiseLinear::LINEAR_TO_ZERO;
  Array<double, 1> p(3);
  p = 1, 2, 3;
  boost::shared_ptr<PiecewiseLinear> pl(new PiecewiseLinear(x, p, t));
  std::string d = serialize_write_string(pl);
  if(false)
    std::cerr << d;
  boost::shared_ptr<PiecewiseLinear> plr =
      serialize_read_string<PiecewiseLinear>(d);
}

BOOST_AUTO_TEST_SUITE_END()
