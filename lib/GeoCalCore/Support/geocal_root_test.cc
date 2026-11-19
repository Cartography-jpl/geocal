#include "unit_test_support.h"
#include "geocal_root.h"
#include <limits>

using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(geocal_root, GlobalFixture)

// This example function comes from the GSL documentation. This is the
// Rosenbrock system of equations

class RosenbrockTest : public VFunctor {
public:
  RosenbrockTest(double av, double bv) : a(av), b(bv) {}
  blitz::Array<double, 1>
  operator()(const blitz::Array<double, 1>& X) const override
  {
    blitz::Array<double, 1> res(2);
    res(0) = a * (1 - X(0));
    res(1) = b * (X(1) - X(0) * X(0));
    return res;
  }
private:
  double a, b;
};

class RosenbrockTestWDer : public VFunctorWithDerivative {
public:
  RosenbrockTestWDer(double av, double bv) : a(av), b(bv) {}
  blitz::Array<double, 1>
  operator()(const blitz::Array<double, 1>& X) const override
  {
    blitz::Array<double, 1> res(2);
    res(0) = a * (1 - X(0));
    res(1) = b * (X(1) - X(0) * X(0));
    return res;
  }
  blitz::Array<double, 2> df(const blitz::Array<double, 1>& X) const override
  {
    blitz::Array<double, 2> res(2, 2);
    res = a, 0, -2 * b * X(0), b;
    return res;
  }
private:
  double a, b;
};

class Test : public DFunctor {
public:
  Test() = default;
  double operator()(const double& x) const override
  {
    return (cos(x) - x) * (cos(x) - x) - 2;
  }
};

class Test2 : public DFunctorWithDerivative {
public:
  Test2(double a, double b) : a_(a, 0, 2), b_(b, 1, 2) {}
  double operator()(const double& x) const override
  {
    return f_with_derivative(x).value();
  }
  AutoDerivative<double> f_with_derivative(double x) const override
  {
    return (std::cos(a_ * x) - a_ * b_ * x) * (std::cos(b_ * x) - x) -
           2 * a_ * a_;
  }
  double df(double X) const override
  {
    AutoDerivative<double> x(X, 0, 1);
    AutoDerivative<double> y =
        (std::cos(a_.value() * x) - a_.value() * b_.value() * x) *
            (std::cos(b_.value() * x) - x) -
        2 * a_.value() * a_.value();
    return y.gradient()(0);
  }
  void a(double A) { a_ = AutoDerivative<double>(A, 0, 2); }
  void b(double B) { b_ = AutoDerivative<double>(B, 1, 2); }
private:
  AutoDerivative<double> a_;
  AutoDerivative<double> b_;
};

BOOST_AUTO_TEST_CASE(multi_root)
{
  RosenbrockTest r(1.0, 10.0);
  blitz::Array<double, 1> xin(2);
  xin = -10.0, -5.0;
  blitz::Array<double, 1> res = root(r, xin, 1e-7);
  blitz::Array<double, 1> res_expect(2);
  res_expect = 1, 1;
  BOOST_CHECK(blitz::all(fabs(res - res_expect) < 1e-8));
}

BOOST_AUTO_TEST_CASE(multi_root_with_der)
{
  RosenbrockTestWDer r(1.0, 10.0);
  blitz::Array<double, 1> xin(2);
  xin = -10.0, -5.0;
  blitz::Array<double, 1> res = root(r, xin, 1e-7);
  blitz::Array<double, 1> res_expect(2);
  res_expect = 1, 1;
  BOOST_CHECK(blitz::all(fabs(res - res_expect) < 1e-8));
}

BOOST_AUTO_TEST_CASE(geocal_1d_root)
{
  Test t;
  double xroot = root(t, 0, 2);
  BOOST_CHECK_CLOSE(xroot, 1.492465, 1e-4);
}

// A bracket of zero width at the root is the root (Rsm::polish_intersection
// gives one when its starting point is the solution; it used to be an
// exception from boost).
class Linear : public DFunctor {
public:
  double operator()(const double& x) const override { return x - 2.5; }
};

BOOST_AUTO_TEST_CASE(zero_width_bracket)
{
  Linear f;
  BOOST_CHECK_EQUAL(root(f, 2.5, 2.5), 2.5);
  // Not a root: still an error
  BOOST_CHECK_THROW(root(f, 3.0, 3.0), std::exception);
}

BOOST_AUTO_TEST_CASE(derivative_calc)
{
  Test2 t(1, 1);
  AutoDerivative<double> xroot = root_with_derivative(t, 0, 2);
  BOOST_CHECK_CLOSE(xroot.value(), 1.492465, 1e-4);

  Array<double, 1> grad_fd(2);
  double eps = 1e-6;
  t.a(1 + eps);
  double xroot2 = root(t, 0, 2, 1e-12, 1e-12);
  grad_fd(0) = (xroot2 - xroot.value()) / eps;
  t.a(1);
  t.b(1 + eps);
  xroot2 = root(t, 0, 2, 1e-12, 1e-12);
  grad_fd(1) = (xroot2 - xroot.value()) / eps;
  BOOST_CHECK_CLOSE(xroot.gradient()(0), grad_fd(0), 1e-2);
  BOOST_CHECK_CLOSE(xroot.gradient()(1), grad_fd(1), 1e-2);
}

class Ftest : public DFunctor {
public:
  Ftest() = default;
  double operator()(const double& X) const override
  {
    return (X - 1) * (X - 1.5) * (X - 3) * (X - 5) * (X - 6);
  }
};

BOOST_AUTO_TEST_CASE(root_list)
{
  Ftest f;
  std::vector<double> res = GeoCal::root_list(f, 0, 7, 0.25);
  BOOST_CHECK_EQUAL(res.size(), static_cast<std::vector<double>::size_type>(5));
  BOOST_CHECK_CLOSE(res[0], 1.0, 1e-4);
  BOOST_CHECK_CLOSE(res[1], 1.5, 1e-4);
  BOOST_CHECK_CLOSE(res[2], 3.0, 1e-4);
  BOOST_CHECK_CLOSE(res[3], 5.0, 1e-4);
  BOOST_CHECK_CLOSE(res[4], 6.0, 1e-4);
  res = GeoCal::root_list(f, 0, 5.5, 0.25);
  BOOST_CHECK_EQUAL(res.size(), static_cast<std::vector<double>::size_type>(4));
  BOOST_CHECK_CLOSE(res[0], 1.0, 1e-4);
  BOOST_CHECK_CLOSE(res[1], 1.5, 1e-4);
  BOOST_CHECK_CLOSE(res[2], 3.0, 1e-4);
  BOOST_CHECK_CLOSE(res[3], 5.0, 1e-4);
}

// f(x; p) = (x - p0) * (x + p1) has roots p0 and -p1. The derivative of the
// root with respect to the parameters is known exactly (implicit
// function theorem gives dx/dp0 = 1 for the root at p0, and dx/dp1 = -1
// for the root at -p1).
class QuadTest : public DFunctorWithDerivative {
public:
  QuadTest(double p0, double p1) : p0_(p0, 0, 2), p1_(p1, 1, 2) {}
  double operator()(const double& x) const override
  {
    return f_with_derivative(x).value();
  }
  AutoDerivative<double> f_with_derivative(double x) const override
  {
    return (x - p0_) * (x + p1_);
  }
  double df(double x) const override
  {
    return 2 * x - p0_.value() + p1_.value();
  }
private:
  AutoDerivative<double> p0_, p1_;
};

BOOST_AUTO_TEST_CASE(root_with_derivative_exact)
{
  QuadTest q(2.0, 3.0);
  AutoDerivative<double> r1 = root_with_derivative(q, 0, 10);
  BOOST_CHECK_CLOSE(r1.value(), 2.0, 1e-6);
  BOOST_CHECK_CLOSE(r1.gradient()(0), 1.0, 1e-5);
  BOOST_CHECK_SMALL(r1.gradient()(1), 1e-6);
  AutoDerivative<double> r2 = root_with_derivative(q, -10, 0);
  BOOST_CHECK_CLOSE(r2.value(), -3.0, 1e-6);
  BOOST_CHECK_SMALL(r2.gradient()(0), 1e-6);
  BOOST_CHECK_CLOSE(r2.gradient()(1), -1.0, 1e-5);
}

BOOST_AUTO_TEST_CASE(root_list_with_derivative)
{
  // Two roots in [-10, 10]: 2 and -3.
  QuadTest q(2.0, 3.0);
  std::vector<AutoDerivative<double>> res = GeoCal::root_list(q, -10, 10, 0.7);
  BOOST_REQUIRE_EQUAL(res.size(),
                      static_cast<std::vector<double>::size_type>(2));
  BOOST_CHECK_CLOSE(res[0].value(), -3.0, 1e-5);
  BOOST_CHECK_CLOSE(res[1].value(), 2.0, 1e-5);
  BOOST_CHECK_CLOSE(res[0].gradient()(1), -1.0, 1e-4);
  BOOST_CHECK_CLOSE(res[1].gradient()(0), 1.0, 1e-4);
  // Root exactly at the upper end of the range, found by the final check
  res = GeoCal::root_list(q, -10, 2.0, 0.7);
  BOOST_REQUIRE_EQUAL(res.size(),
                      static_cast<std::vector<double>::size_type>(2));
  BOOST_CHECK_CLOSE(res[1].value(), 2.0, 1e-5);
  // No roots in range
  res = GeoCal::root_list(q, 5, 10, 0.7);
  BOOST_CHECK_EQUAL(res.size(), static_cast<std::vector<double>::size_type>(0));
  // Bad arguments
  BOOST_CHECK_THROW(GeoCal::root_list(q, 10, -10, 0.7), Exception);
  BOOST_CHECK_THROW(GeoCal::root_list(q, -10, 10, 0.0), Exception);
  BOOST_CHECK_THROW(GeoCal::root_list(q, -10, 10, -1.0), Exception);
}

BOOST_AUTO_TEST_CASE(root_list_bad_arguments)
{
  Ftest f;
  BOOST_CHECK_THROW(GeoCal::root_list(f, 7, 0, 0.25), Exception);
  BOOST_CHECK_THROW(GeoCal::root_list(f, 0, 7, 0.0), Exception);
  // No roots in range
  BOOST_CHECK_EQUAL(GeoCal::root_list(f, 7, 9, 0.25).size(),
                    static_cast<std::vector<double>::size_type>(0));
}

BOOST_AUTO_TEST_CASE(root_failures)
{
  // Interval that doesn't bracket a root (f > 0 at both ends)
  Test t;
  BOOST_CHECK_THROW(root(t, -3, -2), std::exception);
  // Tolerance that can never be met runs out of iterations
  BOOST_CHECK_THROW(root(t, 0, 2, 0.0, 0.0), ConvergenceFailure);
}

// x^2 + 1 has no real root, in either one or two variables.
class NoRoot : public VFunctor {
public:
  blitz::Array<double, 1>
  operator()(const blitz::Array<double, 1>& X) const override
  {
    blitz::Array<double, 1> res(1);
    res(0) = X(0) * X(0) + 1;
    return res;
  }
};

class NoRootWDer : public VFunctorWithDerivative {
public:
  blitz::Array<double, 1>
  operator()(const blitz::Array<double, 1>& X) const override
  {
    blitz::Array<double, 1> res(1);
    res(0) = X(0) * X(0) + 1;
    return res;
  }
  blitz::Array<double, 2> df(const blitz::Array<double, 1>& X) const override
  {
    blitz::Array<double, 2> res(1, 1);
    res = 2 * X(0);
    return res;
  }
};

BOOST_AUTO_TEST_CASE(multi_root_failures)
{
  blitz::Array<double, 1> xin(1);
  xin = 3.0;
  NoRoot nr;
  BOOST_CHECK_THROW(root(nr, xin, 1e-7), ConvergenceFailure);
  NoRootWDer nrd;
  BOOST_CHECK_THROW(root(nrd, xin, 1e-7), ConvergenceFailure);
}

BOOST_AUTO_TEST_CASE(multi_root_initial_unchanged)
{
  // The initial guess shouldn't be modified, and the two algorithms
  // should agree.
  RosenbrockTest r(2.0, 5.0);
  RosenbrockTestWDer rd(2.0, 5.0);
  blitz::Array<double, 1> xin(2);
  xin = -3.0, 4.0;
  blitz::Array<double, 1> res = root(r, xin, 1e-10);
  blitz::Array<double, 1> resd = root(rd, xin, 1e-10);
  BOOST_CHECK_CLOSE(xin(0), -3.0, 1e-10);
  BOOST_CHECK_CLOSE(xin(1), 4.0, 1e-10);
  BOOST_CHECK(blitz::all(fabs(res - resd) < 1e-8));
  BOOST_CHECK(fabs(res(0) - 1) < 1e-8 && fabs(res(1) - 1) < 1e-8);
}

// A function that returns NaN: a ConvergenceFailure, not a hang or a NaN
// root (review pass 2, R2).
class NanFunc : public VFunctor {
public:
  blitz::Array<double, 1>
  operator()(const blitz::Array<double, 1>& X) const override
  {
    blitz::Array<double, 1> res(1);
    res(0) = std::numeric_limits<double>::quiet_NaN() * X(0);
    return res;
  }
};

BOOST_AUTO_TEST_CASE(multi_root_nan)
{
  blitz::Array<double, 1> xin(1);
  xin = 3.0;
  NanFunc nf;
  BOOST_CHECK_THROW(root(nf, xin, 1e-7), ConvergenceFailure);
}

BOOST_AUTO_TEST_SUITE_END()
