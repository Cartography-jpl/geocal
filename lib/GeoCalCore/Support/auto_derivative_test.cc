#include "unit_test_support.h"
#include <numbers>
#include "auto_derivative.h"
#include "derivative_test_support.h"
#include <format>

using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(auto_derivative, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  double xv = 2;
  double yv = 3;
  AutoDerivative<double> x(xv, 0, 2);
  AutoDerivative<double> y(yv, 1, 2);
  AutoDerivative<double> z;

  z = 2 * x + y;
  BOOST_CHECK_CLOSE(z.value(), 2 * xv + yv, 1e-8);
  Array<double, 1> grad(2);
  grad = 2, 1;
  BOOST_CHECK_MATRIX_CLOSE(z.gradient(), grad);

  // Check unary negation operator
  z = -z;
  BOOST_CHECK_CLOSE(z.value(), -(2 * xv + yv), 1e-8);
  grad = -2, -1;
  BOOST_CHECK_MATRIX_CLOSE(z.gradient(), grad);

  z = x * x + x / (x * x + 1);
  BOOST_CHECK_CLOSE(z.value(), xv * xv + xv / (xv * xv + 1), 1e-8);
  grad(0) = 2 * xv + 1 / (xv * xv + 1) -
            xv / ((xv * xv + 1) * (xv * xv + 1)) * (2 * xv);
  grad(1) = 0;
  BOOST_CHECK_MATRIX_CLOSE(z.gradient(), grad);
}

BOOST_AUTO_TEST_CASE(math_function)
{
  AutoDerivative<double> x(5, 0, 1);
  AutoDerivative<double> r;
  r = sqrt(x * x);
  BOOST_CHECK_CLOSE(r.value(), sqrt(5.0 * 5.0), 1e-8);
  BOOST_CHECK_CLOSE(r.gradient()(0), 2 * 5.0 / (2 * sqrt(5.0 * 5.0)), 1e-8);
  r = log(x * x * x);
  BOOST_CHECK_CLOSE(r.value(), log(5.0 * 5.0 * 5.0), 1e-8);
  BOOST_CHECK_CLOSE(r.gradient()(0), 3 / 5.0, 1e-8);
  r = log10(x * x * x);
  BOOST_CHECK_CLOSE(r.value(), log10(5.0 * 5.0 * 5.0), 1e-8);
  BOOST_CHECK_CLOSE(r.gradient()(0), 3 / 5.0 * M_LOG10E, 1e-8);
  r = exp(x * x);
  BOOST_CHECK_CLOSE(r.value(), exp(5.0 * 5.0), 1e-8);
  BOOST_CHECK_CLOSE(r.gradient()(0), 2 * 5.0 * r.value(), 1e-8);

  // Use something within the range of these functions
  AutoDerivative<double> y(0.5, 0, 1);

  r = sin(y * y);
  BOOST_CHECK_CLOSE(r.value(), sin(0.5 * 0.5), 1e-8);
  BOOST_CHECK_CLOSE(r.gradient()(0), 2 * 0.5 * cos(0.5 * 0.5), 1e-8);

  r = asin(y * y);
  BOOST_CHECK_CLOSE(r.value(), asin(0.5 * 0.5), 1e-8);
  BOOST_CHECK_CLOSE(r.gradient()(0), 2 * 0.5 / sqrt(1 - 0.5 * 0.5 * 0.5 * 0.5),
                    1e-8);

  r = cos(y * y);
  BOOST_CHECK_CLOSE(r.value(), cos(0.5 * 0.5), 1e-8);
  BOOST_CHECK_CLOSE(r.gradient()(0), -2 * 0.5 * sin(0.5 * 0.5), 1e-8);

  r = acos(y * y);
  BOOST_CHECK_CLOSE(r.value(), acos(0.5 * 0.5), 1e-8);
  BOOST_CHECK_CLOSE(r.gradient()(0), -2 * 0.5 / sqrt(1 - 0.5 * 0.5 * 0.5 * 0.5),
                    1e-8);

  r = tan(y * y);
  BOOST_CHECK_CLOSE(r.value(), tan(0.5 * 0.5), 1e-8);
  BOOST_CHECK_CLOSE(r.gradient()(0),
                    2 * 0.5 / (cos(0.5 * 0.5) * cos(0.5 * 0.5)), 1e-8);

  r = atan(y * y);
  BOOST_CHECK_CLOSE(r.value(), atan(0.5 * 0.5), 1e-8);
  BOOST_CHECK_CLOSE(r.gradient()(0), 2 * 0.5 / (0.5 * 0.5 * 0.5 * 0.5 + 1),
                    1e-8);

  r = pow(y * y, 2);
  BOOST_CHECK_CLOSE(r.value(), pow(0.5 * 0.5, 2), 1e-8);
  BOOST_CHECK_CLOSE(r.gradient()(0), 2 * 0.5 * 2 * pow(0.5 * 0.5, 1), 1e-8);

  r = y * y * y * y;
  AutoDerivative<double> r2 = pow(y, 4);
  BOOST_CHECK_CLOSE(r.value(), r2.value(), 1e-8);
  BOOST_CHECK_CLOSE(r.gradient()(0), r2.gradient()(0), 1e-8);
}

template<class T> T f(const T& X, const T& Y)
{
  return X * X + X * Y + 2 * Y * Y;
}

BOOST_AUTO_TEST_CASE(func)
{
  double xval = 1;
  double yval = 2;
  double fexpect = xval * xval + xval * yval + 2 * yval * yval;
  BOOST_CHECK_CLOSE(f(xval, yval), fexpect, 1e-8);
  AutoDerivative<double> xauto(xval, 0, 2);
  AutoDerivative<double> yauto(yval, 1, 2);
  AutoDerivative<double> fauto = f(xauto, yauto);
  BOOST_CHECK_CLOSE(fauto.value(), fexpect, 1e-8);
  double dfdx_expect = 2 * xval + yval;
  double dfdy_expect = xval + 4 * yval;
  BOOST_CHECK_CLOSE(fauto.gradient()(0), dfdx_expect, 1e-8);
  BOOST_CHECK_CLOSE(fauto.gradient()(1), dfdy_expect, 1e-8);
}

BOOST_AUTO_TEST_CASE(array)
{
  Array<AutoDerivative<double>, 1> a(2);
  a(0) = AutoDerivative<double>(1, 0, 2);
  a(1) = 2 * AutoDerivative<double>(2, 1, 2);
  AutoDerivative<double> sm;
  sm = sum(a);
  BOOST_CHECK_CLOSE(sm.value(), 1 + 2 * 2, 1e-8);
  BOOST_CHECK_CLOSE(sm.gradient()(0), 1, 1e-8);
  BOOST_CHECK_CLOSE(sm.gradient()(1), 2, 1e-8);
  Array<AutoDerivative<double>, 1> av(log(a));
  BOOST_CHECK_CLOSE(av(1).value(), log(4), 1e-8);
  BOOST_CHECK_CLOSE(av(1).gradient()(1), 2.0 / 4, 1e-8);
  av = exp(a);
  BOOST_CHECK_CLOSE(av(1).value(), exp(4), 1e-8);
  BOOST_CHECK_CLOSE(av(1).gradient()(1), exp(4) * 2, 1e-8);
}

BOOST_AUTO_TEST_CASE(array_assignment)
{
  Array<AutoDerivative<double>, 1> a(2);
  Array<double, 1> b(2);
  b = 1, 2;
  a = 2;
  a = a + b;
  a = cast<AutoDerivative<double>>(b);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<AutoDerivative<double>> x(
      new AutoDerivative<double>(3, 0, 2));
  std::string d = serialize_write_string(x);
  if(false)
    // Can dump to screen, if we want to see the text
    std::cerr << d;
  std::shared_ptr<AutoDerivative<double>> xr =
      serialize_read_string<AutoDerivative<double>>(d);
  BOOST_CHECK_CLOSE(xr->value(), x->value(), 1e-8);
  BOOST_CHECK_EQUAL(xr->number_variable(), x->number_variable());
  BOOST_CHECK_MATRIX_CLOSE(xr->gradient(), x->gradient());
}

using AD = AutoDerivative<double>;
using ADV = std::vector<AD>;

BOOST_AUTO_TEST_CASE(operators_vs_finite_difference)
{
  // Each operator, with variable and constant (double) arguments, at
  // several points, against a finite difference. check_derivative returns
  // the largest derivative, to make sure we aren't testing something flat.
  for(double x : {0.7, 2.3, -1.9})
    for(double y : {1.1, -3.4, 0.45}) {
      std::vector<double> p;
      p.push_back(x);
      p.push_back(y);
      BOOST_CHECK(check_derivative([](const ADV& v) { return v[0] + v[1]; }, p,
                                   1e-6, 1e-6, "x+y") > 0.5);
      BOOST_CHECK(check_derivative([](const ADV& v) { return v[0] - v[1]; }, p,
                                   1e-6, 1e-6, "x-y") > 0.5);
      BOOST_CHECK(check_derivative([](const ADV& v) { return v[0] * v[1]; }, p,
                                   1e-6, 1e-6, "x*y") > 0.4);
      BOOST_CHECK(check_derivative([](const ADV& v) { return v[0] / v[1]; }, p,
                                   1e-6, 1e-6, "x/y") > 0.1);
      check_derivative([](const ADV& v) { return -v[0] * v[1]; }, p, 1e-6, 1e-6,
                       "-x*y");
      check_derivative([](const ADV& v) { return +v[0] * v[1]; }, p, 1e-6, 1e-6,
                       "+x*y");
      // Scalar (double) on either side
      check_derivative([](const ADV& v) { return v[0] + 2.5; }, p, 1e-6, 1e-6,
                       "x+c");
      check_derivative([](const ADV& v) { return 2.5 + v[0]; }, p, 1e-6, 1e-6,
                       "c+x");
      check_derivative([](const ADV& v) { return v[0] - 2.5; }, p, 1e-6, 1e-6,
                       "x-c");
      check_derivative([](const ADV& v) { return 2.5 - v[0]; }, p, 1e-6, 1e-6,
                       "c-x");
      check_derivative([](const ADV& v) { return v[0] * 2.5; }, p, 1e-6, 1e-6,
                       "x*c");
      check_derivative([](const ADV& v) { return 2.5 * v[0]; }, p, 1e-6, 1e-6,
                       "c*x");
      check_derivative([](const ADV& v) { return v[0] / 2.5; }, p, 1e-6, 1e-6,
                       "x/c");
      check_derivative([](const ADV& v) { return 2.5 / v[0]; }, p, 1e-6, 1e-6,
                       "c/x");
      // Compound assignment
      check_derivative(
          [](const ADV& v) {
            AD r = v[0];
            r += v[1];
            r *= v[0];
            r -= v[1] * v[1];
            r /= (v[1] * v[1] + 1.0);
            return r;
          },
          p, 1e-6, 1e-6, "compound AD");
      check_derivative(
          [](const ADV& v) {
            AD r = v[0] * v[1];
            r += 3.0;
            r -= 0.5;
            r *= 4.0;
            r /= 8.0;
            return r;
          },
          p, 1e-6, 1e-6, "compound double");
      // Longer expression, using the pieces together
      check_derivative(
          [](const ADV& v) {
            return (v[0] * v[0] + v[1]) / (1.0 + v[0] * v[0] * v[1] * v[1]) -
                   2.0 / (3.0 + v[1] * v[1]);
          },
          p, 1e-6, 1e-6, "expression");
    }
}

BOOST_AUTO_TEST_CASE(math_vs_finite_difference)
{
  using F1 = std::function<AD(const AD&)>;
  struct Case {
    const char* name;
    F1 f;
    std::vector<double> x;
  };
  std::vector<Case> cases = {
      {.name = "sqrt",
       .f = [](const AD& x) { return std::sqrt(x); },
       .x = {0.2, 1.0, 7.5}},
      {.name = "exp",
       .f = [](const AD& x) { return std::exp(x); },
       .x = {-2.0, 0.3, 1.7}},
      {.name = "log",
       .f = [](const AD& x) { return std::log(x); },
       .x = {0.2, 1.0, 7.5}},
      {.name = "log10",
       .f = [](const AD& x) { return std::log10(x); },
       .x = {0.2, 1.0, 7.5}},
      {.name = "sin",
       .f = [](const AD& x) { return std::sin(x); },
       .x = {-2.0, 0.3, 1.7, 40.0}},
      {.name = "cos",
       .f = [](const AD& x) { return std::cos(x); },
       .x = {-2.0, 0.3, 1.7, 40.0}},
      {.name = "tan",
       .f = [](const AD& x) { return std::tan(x); },
       .x = {-1.2, 0.3, 1.0}},
      {.name = "asin",
       .f = [](const AD& x) { return std::asin(x); },
       .x = {-0.9, 0.0, 0.4}},
      {.name = "acos",
       .f = [](const AD& x) { return std::acos(x); },
       .x = {-0.9, 0.0, 0.4}},
      {.name = "atan",
       .f = [](const AD& x) { return std::atan(x); },
       .x = {-5.0, 0.0, 0.4, 20}},
      {.name = "pow(x, 2.5)",
       .f = [](const AD& x) { return std::pow(x, 2.5); },
       .x = {0.3, 1.0, 4.2}},
      {.name = "pow(x, -1)",
       .f = [](const AD& x) { return std::pow(x, -1.0); },
       .x = {0.3, 1.0, 4.2}},
      {.name = "pow(2.5, x)",
       .f = [](const AD& x) { return std::pow(2.5, x); },
       .x = {-1.3, 0.0, 2.2}},
      {.name = "pow2",
       .f = [](const AD& x) { return blitz::pow2(x); },
       .x = {-1.3, 0.0, 2.2}},
      {.name = "composite",
       .f =
           [](const AD& x) {
             return std::sin(std::exp(x) / (1.0 + x * x)) *
                    std::sqrt(1.0 + x * x);
           },
       .x = {-0.8, 0.1, 0.9}}};
  for(auto& c : cases)
    for(double x : c.x) {
      double scale =
          check_derivative(c.f, x, 1e-6, 1e-6,
                           std::string(c.name) + " at " + std::format("{}", x));
      // Make sure we aren't testing a function that is flat here (pow2
      // has zero derivative at 0)
      if(x != 0.0)
        BOOST_CHECK_MESSAGE(scale > 1e-3, c.name << " derivative too small");
    }
  // Functions of 2 arguments, derivative with respect to each
  for(double y : {-2.0, 0.5, 3.0})
    for(double x : {-1.5, 0.7, 2.0}) {
      std::vector<double> p;
      p.push_back(y);
      p.push_back(x);
      BOOST_CHECK(
          check_derivative([](const ADV& v) { return std::atan2(v[0], v[1]); },
                           p, 1e-6, 1e-6, "atan2") > 0.01);
      check_derivative(
          [](const ADV& v) {
            return std::atan2(v[0] * v[1], 1.0 + v[0] * v[0]);
          },
          p, 1e-6, 1e-6, "atan2 composite");
    }
}

BOOST_AUTO_TEST_CASE(math_values)
{
  // Quadrant handling of atan2, which finite difference doesn't check
  BOOST_CHECK_CLOSE(std::atan2(AD(1.0, 0, 2), AD(-1.0, 1, 2)).value(),
                    3 * std::numbers::pi / 4, 1e-8);
  BOOST_CHECK_CLOSE(std::atan2(AD(-1.0, 0, 2), AD(-1.0, 1, 2)).value(),
                    -3 * std::numbers::pi / 4, 1e-8);
  // Exact values from known identities
  BOOST_CHECK_CLOSE(std::sqrt(AD(2.25, 0, 1)).value(), 1.5, 1e-10);
  BOOST_CHECK_CLOSE(std::exp(AD(1.0, 0, 1)).value(), M_E, 1e-10);
  BOOST_CHECK_CLOSE(std::log(AD(M_E, 0, 1)).value(), 1.0, 1e-10);
  BOOST_CHECK_CLOSE(std::log10(AD(1000.0, 0, 1)).value(), 3.0, 1e-10);
  BOOST_CHECK_CLOSE(std::asin(AD(1.0, 0, 1)).value(), std::numbers::pi / 2,
                    1e-10);
  BOOST_CHECK_CLOSE(std::acos(AD(-1.0, 0, 1)).value(), std::numbers::pi, 1e-10);
  BOOST_CHECK_CLOSE(std::atan(AD(1.0, 0, 1)).value(), std::numbers::pi / 4,
                    1e-10);
  BOOST_CHECK_CLOSE(std::pow(AD(3.0, 0, 1), 3.0).value(), 27.0, 1e-10);
  BOOST_CHECK_CLOSE(std::pow(2.0, AD(10.0, 0, 1)).value(), 1024.0, 1e-10);
  BOOST_CHECK_CLOSE(blitz::pow2(AD(-3.0, 0, 1)).value(), 9.0, 1e-10);
  // x^0 at x = 0 and 0^y: the value is constant, so the gradient is 0
  // (it was NaN, finding 46)
  AD p0 = std::pow(AD(0.0, 0, 2), 0.0);
  BOOST_CHECK_EQUAL(p0.value(), 1.0);
  BOOST_CHECK_EQUAL(p0.number_variable(), 2);
  BOOST_CHECK_EQUAL(p0.gradient()(0), 0.0);
  BOOST_CHECK_EQUAL(p0.gradient()(1), 0.0);
  AD p1 = std::pow(0.0, AD(2.0, 1, 2));
  BOOST_CHECK_EQUAL(p1.value(), 0.0);
  BOOST_CHECK_EQUAL(p1.gradient()(0), 0.0);
  BOOST_CHECK_EQUAL(p1.gradient()(1), 0.0);
  // Away from 0 the exponent 0 gives the same gradient as before, 0
  BOOST_CHECK_EQUAL(std::pow(AD(2.0, 0, 1), 0.0).gradient()(0), 0.0);
  // Domain errors
  BOOST_CHECK_THROW(std::asin(AD(1.5, 0, 1)), Exception);
  BOOST_CHECK_THROW(std::asin(AD(-1.5, 0, 1)), Exception);
  BOOST_CHECK_THROW(std::acos(AD(1.5, 0, 1)), Exception);
  BOOST_CHECK_THROW(std::acos(AD(-1.5, 0, 1)), Exception);
}

BOOST_AUTO_TEST_CASE(atan2_one_constant)
{
  // Finding 151: atan2 with exactly one constant operand combined a
  // gradient of size 2 with one of size 0 (a segmentation fault)
  double x0 = 0.4, y0 = 0.3;
  double r2 = x0 * x0 + y0 * y0;
  AD r = std::atan2(AD(y0, 0, 2), AD(x0));
  BOOST_CHECK_CLOSE(r.value(), std::atan2(y0, x0), 1e-12);
  BOOST_CHECK_EQUAL(r.number_variable(), 2);
  BOOST_CHECK_CLOSE(r.gradient()(0), x0 / r2, 1e-12);
  BOOST_CHECK_SMALL(r.gradient()(1), 1e-15);
  r = std::atan2(AD(y0), AD(x0, 1, 2));
  BOOST_CHECK_CLOSE(r.value(), std::atan2(y0, x0), 1e-12);
  BOOST_CHECK_EQUAL(r.number_variable(), 2);
  BOOST_CHECK_SMALL(r.gradient()(0), 1e-15);
  BOOST_CHECK_CLOSE(r.gradient()(1), -y0 / r2, 1e-12);
  // Gradients of different sizes raise
  BOOST_CHECK_THROW(std::atan2(AD(y0, 0, 2), AD(x0, 0, 3)), Exception);
}

BOOST_AUTO_TEST_CASE(constants)
{
  // Functions of constants (no gradient) give constants, with right value
  AD c(0.4);
  BOOST_CHECK(std::sqrt(c).is_constant());
  BOOST_CHECK(std::exp(c).is_constant());
  BOOST_CHECK(std::log(c).is_constant());
  BOOST_CHECK(std::log10(c).is_constant());
  BOOST_CHECK(std::sin(c).is_constant());
  BOOST_CHECK(std::cos(c).is_constant());
  BOOST_CHECK(std::tan(c).is_constant());
  BOOST_CHECK(std::asin(c).is_constant());
  BOOST_CHECK(std::acos(c).is_constant());
  BOOST_CHECK(std::atan(c).is_constant());
  BOOST_CHECK(std::atan2(c, AD(0.7)).is_constant());
  BOOST_CHECK(std::pow(c, 3.0).is_constant());
  BOOST_CHECK(std::pow(3.0, c).is_constant());
  BOOST_CHECK(blitz::pow2(c).is_constant());
  BOOST_CHECK_CLOSE(std::sqrt(c).value(), std::sqrt(0.4), 1e-10);
  BOOST_CHECK_CLOSE(std::asin(c).value(), std::asin(0.4), 1e-10);
  BOOST_CHECK_CLOSE(std::atan2(c, AD(0.7)).value(), std::atan2(0.4, 0.7),
                    1e-10);
  BOOST_CHECK_CLOSE(std::pow(c, 3.0).value(), 0.064, 1e-10);
  // Arithmetic on constants stays constant
  BOOST_CHECK((c * c + 2.0 - c / 3.0).is_constant());
  // Mixing a constant and a variable gives a gradient only from the
  // variable
  AD x(2.0, 0, 2);
  AD r = x * c + c;
  BOOST_CHECK_EQUAL(r.number_variable(), 2);
  BOOST_CHECK_CLOSE(r.gradient()(0), 0.4, 1e-10);
  BOOST_CHECK_CLOSE(r.gradient()(1) + 1.0, 1.0, 1e-10);
  r = c * x;
  BOOST_CHECK_CLOSE(r.gradient()(0), 0.4, 1e-10);
  r = c / x;
  BOOST_CHECK_CLOSE(r.gradient()(0), -0.4 / 4.0, 1e-10);
  r = c - x;
  BOOST_CHECK_CLOSE(r.gradient()(0), -1.0, 1e-10);
  r = c + x;
  BOOST_CHECK_CLOSE(r.gradient()(0), 1.0, 1e-10);
  AD q = c;
  q += x;
  BOOST_CHECK_CLOSE(q.gradient()(0), 1.0, 1e-10);
  q = c;
  q -= x;
  BOOST_CHECK_CLOSE(q.gradient()(0), -1.0, 1e-10);
  q = c;
  q *= x;
  BOOST_CHECK_CLOSE(q.gradient()(0), 0.4, 1e-10);
  q = c;
  q /= x;
  BOOST_CHECK_CLOSE(q.gradient()(0), -0.4 / 4.0, 1e-10);
}

BOOST_AUTO_TEST_CASE(construct_and_compare)
{
  AD x(3.0, 1, 3);
  BOOST_CHECK_EQUAL(x.number_variable(), 3);
  BOOST_CHECK(!x.is_constant());
  BOOST_CHECK_EQUAL(x.gradient()(0), 0.0);
  BOOST_CHECK_EQUAL(x.gradient()(1), 1.0);
  AD y(x.copy());
  y.gradient()(0) = 5.0;
  // copy is deep
  BOOST_CHECK_EQUAL(x.gradient()(0), 0.0);
  AD z(x);
  z.gradient()(2) = 7.0;
  BOOST_CHECK_EQUAL(x.gradient()(2), 0.0);
  // Construct from value and gradient
  blitz::Array<double, 1> g(2);
  g = 1.5, 2.5;
  AD w(4.0, g);
  BOOST_CHECK_EQUAL(w.number_variable(), 2);
  BOOST_CHECK_EQUAL(w.gradient()(1), 2.5);
  // Comparison is of the value only
  BOOST_CHECK(x < AD(4.0));
  BOOST_CHECK(x < 4.0);
  BOOST_CHECK(!(x < 3.0));
  BOOST_CHECK(x == 3.0);
  BOOST_CHECK(x == AD(3.0, 0, 1));
  BOOST_CHECK(!(x == 4.0));
  // Assignment with the same and different number of variables
  AD a(1.0, 0, 3);
  a = x;
  BOOST_CHECK_EQUAL(a.gradient()(1), 1.0);
  AD b(1.0, 0, 2);
  b = x;
  BOOST_CHECK_EQUAL(b.number_variable(), 3);
  b = AD(2.0);
  BOOST_CHECK(b.is_constant());
  // Value is writeable
  b.value() = 9.0;
  BOOST_CHECK_EQUAL(b.value(), 9.0);
  // print
  std::ostringstream os;
  os << x;
  BOOST_CHECK(os.str().contains("AutoDerivative"));
  BOOST_CHECK(os.str().contains("Value: 3"));
}

BOOST_AUTO_TEST_CASE(auto_derivative_ref)
{
  double v = 3.0;
  blitz::Array<double, 1> grad(2);
  grad = 1.0, 2.0;
  AutoDerivativeRef<double> ref(v, grad);
  BOOST_CHECK_EQUAL(ref.value(), 3.0);
  BOOST_CHECK_EQUAL(ref.gradient()(1), 2.0);
  // Converting to AutoDerivative is a copy
  AD ad(ref);
  ad.gradient()(0) = 10.0;
  BOOST_CHECK_EQUAL(grad(0), 1.0);
  // Arithmetic gives the usual AutoDerivative result
  AutoDerivativeRef<double> ref2(v, grad);
  AD s = ref + ref2;
  BOOST_CHECK_EQUAL(s.value(), 6.0);
  BOOST_CHECK_EQUAL(s.gradient()(1), 4.0);
  AD d = ref - ref2;
  BOOST_CHECK_EQUAL(d.value(), 0.0);
  BOOST_CHECK_EQUAL(d.gradient()(0), 0.0);
  AD m = ref * ref2;
  BOOST_CHECK_EQUAL(m.value(), 9.0);
  BOOST_CHECK_EQUAL(m.gradient()(1), 12.0);
  AD q = ref / ref2;
  BOOST_CHECK_EQUAL(q.value(), 1.0);
  BOOST_CHECK_SMALL(q.gradient()(1), 1e-14);
  AD n = -ref;
  BOOST_CHECK_EQUAL(n.value(), -3.0);
  BOOST_CHECK_EQUAL(n.gradient()(0), -1.0);
  AD pl = +ref;
  BOOST_CHECK_EQUAL(pl.value(), 3.0);
  AD r1 = ref + 1.0, r2 = ref - 1.0, r3 = ref * 2.0, r4 = ref / 2.0;
  BOOST_CHECK_EQUAL(r1.value(), 4.0);
  BOOST_CHECK_EQUAL(r2.value(), 2.0);
  BOOST_CHECK_EQUAL(r3.gradient()(1), 4.0);
  BOOST_CHECK_EQUAL(r4.gradient()(1), 1.0);
  AD l1 = 1.0 + ref, l2 = 1.0 - ref, l3 = 2.0 * ref, l4 = 6.0 / ref;
  BOOST_CHECK_EQUAL(l1.value(), 4.0);
  BOOST_CHECK_EQUAL(l2.value(), -2.0);
  BOOST_CHECK_EQUAL(l2.gradient()(1), -2.0);
  BOOST_CHECK_EQUAL(l3.gradient()(1), 4.0);
  BOOST_CHECK_EQUAL(l4.value(), 2.0);
  BOOST_CHECK_CLOSE(l4.gradient()(1), -6.0 * 2.0 / 9.0, 1e-10);
  // Assignment writes through to the referenced value and gradient
  AD src(5.0, 1, 2);
  ref = src;
  BOOST_CHECK_EQUAL(v, 5.0);
  BOOST_CHECK_EQUAL(grad(0), 0.0);
  BOOST_CHECK_EQUAL(grad(1), 1.0);
  // Assigning a constant zeros the gradient
  ref = AD(7.0);
  BOOST_CHECK_EQUAL(v, 7.0);
  BOOST_CHECK_EQUAL(grad(1), 0.0);
  // Assign from another ref
  double v3 = 11.0;
  blitz::Array<double, 1> g3(2);
  g3 = 3.0, 4.0;
  AutoDerivativeRef<double> ref3(v3, g3);
  ref = ref3;
  BOOST_CHECK_EQUAL(v, 11.0);
  BOOST_CHECK_EQUAL(grad(1), 4.0);
  // Wrong number of variables is an error
  BOOST_CHECK_THROW(ref = AD(1.0, 0, 3), Exception);
  double v4 = 1.0;
  blitz::Array<double, 1> g4(3);
  g4 = 0.0;
  AutoDerivativeRef<double> ref4(v4, g4);
  BOOST_CHECK_THROW(ref = ref4, Exception);
  // A ref with no gradient assigned to ref gives zero gradient
  double v5 = 2.0;
  AutoDerivativeRef<double> ref5(v5);
  ref = ref5;
  BOOST_CHECK_EQUAL(v, 2.0);
  BOOST_CHECK_EQUAL(grad(1), 0.0);
  std::ostringstream os;
  os << ref;
  BOOST_CHECK(!os.str().empty());
}

BOOST_AUTO_TEST_CASE(jacobian_functions)
{
  // jacobian() and auto_derivative() are inverses of each other, for each
  // dimension of array.
  blitz::Array<double, 1> v1(3);
  v1 = 1, 2, 3;
  blitz::Array<double, 2> j1(3, 2);
  j1 = 1, 2, 3, 4, 5, 6;
  blitz::Array<AD, 1> a1 = GeoCal::auto_derivative(v1, j1);
  BOOST_CHECK_EQUAL(a1(2).value(), 3.0);
  BOOST_CHECK_EQUAL(a1(2).gradient()(1), 6.0);
  BOOST_CHECK_MATRIX_CLOSE(jacobian(a1), j1);
  // no variables
  blitz::Array<double, 2> jempty(3, 0);
  blitz::Array<AD, 1> a1c = GeoCal::auto_derivative(v1, jempty);
  BOOST_CHECK(a1c(0).is_constant());
  BOOST_CHECK_EQUAL(jacobian(a1c).cols(), 0);
  // Mixed constant and variable rows
  a1(1) = AD(2.0);
  blitz::Array<double, 2> jm = jacobian(a1);
  BOOST_CHECK_EQUAL(jm(1, 0), 0.0);
  BOOST_CHECK_EQUAL(jm(1, 1), 0.0);
  BOOST_CHECK_EQUAL(jm(2, 1), 6.0);
  // i_th variable version
  blitz::Array<AD, 1> a1i = GeoCal::auto_derivative(v1, 2, 4);
  blitz::Array<double, 2> j1i = jacobian(a1i);
  BOOST_CHECK_EQUAL(j1i.cols(), 4);
  BOOST_CHECK_EQUAL(j1i(0, 2), 1.0);
  BOOST_CHECK_EQUAL(j1i(0, 1), 0.0);
  // 2D
  blitz::Array<double, 2> v2(2, 3);
  v2 = 1, 2, 3, 4, 5, 6;
  blitz::Array<double, 3> j2(2, 3, 2);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      for(int k = 0; k < 2; ++k)
        j2(i, j, k) = 100 * i + 10 * j + k;
  blitz::Array<AD, 2> a2 = GeoCal::auto_derivative(v2, j2);
  BOOST_CHECK_EQUAL(a2(1, 2).value(), 6.0);
  BOOST_CHECK_EQUAL(a2(1, 2).gradient()(1), 121.0);
  BOOST_CHECK_MATRIX_CLOSE(jacobian(a2), j2);
  a2(0, 0) = AD(0.0);
  BOOST_CHECK_EQUAL(jacobian(a2)(0, 0, 1), 0.0);
  blitz::Array<double, 3> j2e(2, 3, 0);
  BOOST_CHECK(GeoCal::auto_derivative(v2, j2e)(0, 0).is_constant());
  // 3D
  blitz::Array<double, 3> v3(2, 2, 2);
  v3 = 1, 2, 3, 4, 5, 6, 7, 8;
  blitz::Array<double, 4> j3(2, 2, 2, 2);
  j3 = 0;
  j3(1, 1, 1, 0) = 9.0;
  j3(0, 1, 0, 1) = 8.0;
  blitz::Array<AD, 3> a3 = GeoCal::auto_derivative(v3, j3);
  BOOST_CHECK_EQUAL(a3(1, 1, 1).value(), 8.0);
  BOOST_CHECK_EQUAL(a3(1, 1, 1).gradient()(0), 9.0);
  BOOST_CHECK_MATRIX_CLOSE(jacobian(a3), j3);
  blitz::Array<double, 4> j3e(2, 2, 2, 0);
  BOOST_CHECK(GeoCal::auto_derivative(v3, j3e)(0, 0, 0).is_constant());
  a3(0, 0, 0) = AD(0.0);
  BOOST_CHECK_EQUAL(jacobian(a3)(0, 0, 0, 0), 0.0);
  // 4D, only the jacobian direction exists
  blitz::Array<AD, 4> a4(2, 2, 2, 2);
  a4 = AD(1.0, 0, 2);
  a4(1, 1, 1, 1) = AD(2.0, 1, 2);
  a4(0, 0, 0, 0) = AD(3.0);
  blitz::Array<double, 5> j4 = jacobian(a4);
  BOOST_CHECK_EQUAL(j4.extent(4), 2);
  BOOST_CHECK_EQUAL(j4(1, 1, 1, 1, 1), 1.0);
  BOOST_CHECK_EQUAL(j4(1, 1, 1, 1, 0), 0.0);
  BOOST_CHECK_EQUAL(j4(0, 0, 0, 0, 0), 0.0);
  BOOST_CHECK_EQUAL(j4(0, 1, 0, 0, 0), 1.0);
  // 3D with no variables, all constant
  blitz::Array<AD, 3> a3c(2, 2, 2);
  a3c = AD(1.0);
  BOOST_CHECK_EQUAL(jacobian(a3c).extent(3), 0);
  blitz::Array<AD, 2> a2c(2, 2);
  a2c = AD(1.0);
  BOOST_CHECK_EQUAL(jacobian(a2c).extent(2), 0);
  // value and auto_derivative functions applied to arrays
  blitz::Array<double, 1> vv(a1.shape());
  vv = blitz::value(a1);
  BOOST_CHECK_EQUAL(vv(2), 3.0);
  blitz::Array<AD, 1> ac(v1.shape());
  ac = blitz::auto_derivative(v1);
  BOOST_CHECK(ac(1).is_constant());
  BOOST_CHECK_EQUAL(ac(1).value(), 2.0);
}

// Check that the finite difference helper really does catch a wrong
// derivative. This function has the right value x * y, but the derivative
// with respect to x is wrong. We expect exactly 1 failure, for that
// derivative, and not for y.
BOOST_AUTO_TEST_CASE(derivative_helper_detects_error,
                     *boost::unit_test::expected_failures(1))
{
  std::vector<double> p;
  p.push_back(2.0);
  p.push_back(3.0);
  check_derivative(
      [](const ADV& v) {
        blitz::Array<double, 1> g(2);
        g = v[1].value() * 1.01, v[0].value();
        return AD(v[0].value() * v[1].value(), g);
      },
      p, 1e-6, 1e-6, "deliberately wrong");
}

BOOST_AUTO_TEST_CASE(different_number_variable)
{
  // Bug hunt finding 156: two gradients of different sizes were combined
  // with no error (blitz doesn't check), reading past the shorter one or
  // cutting the longer one. A constant still goes with anything.
  AutoDerivative<double> x2(1.0, 0, 2), x3(2.0, 2, 3), c(3.0);
  BOOST_CHECK_THROW(x2 + x3, Exception);
  BOOST_CHECK_THROW(x3 + x2, Exception);
  BOOST_CHECK_THROW(x3 - x2, Exception);
  BOOST_CHECK_THROW(x3 * x2, Exception);
  BOOST_CHECK_THROW(x3 / x2, Exception);
  AutoDerivative<double> y = x3;
  BOOST_CHECK_THROW(y += x2, Exception);
  // Unchanged by the failed operation
  BOOST_CHECK_EQUAL(y.value(), 2.0);
  BOOST_CHECK_EQUAL((x2 + c).number_variable(), 2);
  BOOST_CHECK_EQUAL((c * x3).number_variable(), 3);
  blitz::Array<AutoDerivative<double>, 1> a(3);
  a = x2, x3, c;
  BOOST_CHECK_THROW(jacobian(a), Exception);
  a = c, x3, x3;
  BOOST_CHECK_EQUAL(jacobian(a).cols(), 3);
}

BOOST_AUTO_TEST_SUITE_END()
