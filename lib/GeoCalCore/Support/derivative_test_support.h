#pragma once
// Helpers for unit tests of functions that calculate derivatives using
// AutoDerivative or ArrayAd. These compare the derivative that the
// function calculates against a central finite difference of the value
// of the function. This is independent of how the derivative was
// calculated, so it survives changes to the implementation (e.g.,
// replacing AutoDerivative with something else).
//
// Tolerances are relative to the largest derivative in the function (so
// a derivative that is exactly zero is not a problem). The default
// tolerance of 1e-6 is comfortably above the error from a central
// difference with the default step size, but far below any actual
// mistake in a derivative.

#include "unit_test_support.h"
#include "auto_derivative.h"
#include "array_ad.h"
#include <cmath>
#include <functional>
#include <string>
#include <vector>

namespace GeoCal {

/// Function of several scalar variables, returning a scalar.
using ScalarAdFunction = std::function<AutoDerivative<double>(
    const std::vector<AutoDerivative<double>>&)>;

/// Function of an array of variables, returning an array.
using ArrayAdFunction =
    std::function<ArrayAd<double, 1>(const ArrayAd<double, 1>&)>;

//-----------------------------------------------------------------------
/// Check the derivative that F calculates, at the point X, against a
/// central finite difference. Each of the variables in X is given a
/// gradient with respect to all the variables, so the gradient
/// F returns should be the derivatives with respect to X in order.
///
/// Also checks that the value from the AutoDerivative evaluation agrees
/// with an evaluation with plain constants (no gradient). Returns the
/// largest absolute derivative found, which a test can use to make sure
/// that it is not testing a function that is accidentally flat.
//-----------------------------------------------------------------------

inline double check_derivative(const ScalarAdFunction& F,
                               const std::vector<double>& X,
                               double Rel_tol = 1e-6, double Step = 1e-6,
                               const std::string& Msg = "")
{
  int n = static_cast<int>(X.size());
  std::vector<AutoDerivative<double>> xad;
  xad.reserve(static_cast<std::size_t>(n));
  for(int i = 0; i < n; ++i)
    xad.push_back(AutoDerivative<double>(X[static_cast<std::size_t>(i)], i, n));
  AutoDerivative<double> f = F(xad);
  BOOST_REQUIRE_MESSAGE(f.number_variable() == n || f.number_variable() == 0,
                        Msg << ": gradient has wrong number of variables "
                            << f.number_variable() << " expected " << n);
  std::vector<AutoDerivative<double>> xconst;
  xconst.reserve(static_cast<std::size_t>(n));
  for(int i = 0; i < n; ++i)
    xconst.push_back(AutoDerivative<double>(X[static_cast<std::size_t>(i)]));
  double fv = F(xconst).value();
  BOOST_CHECK_MESSAGE(std::abs(f.value() - fv) <= 1e-12 * (1 + std::abs(fv)),
                      Msg << ": value with derivative " << f.value()
                          << " differs from value without " << fv);
  std::vector<double> fd(static_cast<std::size_t>(n));
  double scale = 0;
  for(std::size_t j = 0; j < static_cast<std::size_t>(n); ++j) {
    double h = Step * std::max(1.0, std::abs(X[j]));
    std::vector<AutoDerivative<double>> xp = xconst, xm = xconst;
    xp[j] = AutoDerivative<double>(X[j] + h);
    xm[j] = AutoDerivative<double>(X[j] - h);
    fd[j] = (F(xp).value() - F(xm).value()) / (2 * h);
    scale = std::max(scale, std::abs(fd[j]));
  }
  for(int j = 0; j < n; ++j) {
    double ad = (f.number_variable() == 0 ? 0.0 : f.gradient()(j));
    BOOST_CHECK_MESSAGE(std::abs(ad - fd[static_cast<std::size_t>(j)]) <=
                            Rel_tol * scale + 1e-10,
                        Msg << ": derivative wrt variable " << j << " is " << ad
                            << ", finite difference gives "
                            << fd[static_cast<std::size_t>(j)]);
  }
  return scale;
}

//-----------------------------------------------------------------------
/// Version for a single variable.
//-----------------------------------------------------------------------

inline double check_derivative(
    const std::function<AutoDerivative<double>(const AutoDerivative<double>&)>&
        F,
    double X, double Rel_tol = 1e-6, double Step = 1e-6,
    const std::string& Msg = "")
{
  return check_derivative(
      [&F](const std::vector<AutoDerivative<double>>& x) { return F(x[0]); },
      std::vector<double>(1, X), Rel_tol, Step, Msg);
}

//-----------------------------------------------------------------------
/// Check the Jacobian that F calculates, at the point X, against a
/// central finite difference. F is passed an ArrayAd with n variables,
/// and an identity Jacobian, and should return an ArrayAd with
/// derivatives with respect to those variables.
//-----------------------------------------------------------------------

inline double check_derivative_array(const ArrayAdFunction& F,
                                     const blitz::Array<double, 1>& X,
                                     double Rel_tol = 1e-6, double Step = 1e-6,
                                     const std::string& Msg = "")
{
  int n = X.rows();
  ArrayAd<double, 1> xad(n, n);
  xad.value() = X;
  xad.jacobian() = 0;
  for(int i = 0; i < n; ++i)
    xad.jacobian()(i, i) = 1.0;
  ArrayAd<double, 1> f = F(xad);
  BOOST_REQUIRE_MESSAGE(f.number_variable() == n || f.is_constant(),
                        Msg << ": Jacobian has wrong number of variables");
  int m = f.rows();
  blitz::Array<double, 2> fd(m, n);
  double scale = 0;
  for(int j = 0; j < n; ++j) {
    double h = Step * std::max(1.0, std::abs(X(j)));
    blitz::Array<double, 1> xp(X.copy()), xm(X.copy());
    xp(j) += h;
    xm(j) -= h;
    blitz::Array<double, 1> fp = F(ArrayAd<double, 1>(xp, true)).value();
    blitz::Array<double, 1> fm = F(ArrayAd<double, 1>(xm, true)).value();
    BOOST_REQUIRE_EQUAL(fp.rows(), m);
    for(int i = 0; i < m; ++i) {
      fd(i, j) = (fp(i) - fm(i)) / (2 * h);
      scale = std::max(scale, std::abs(fd(i, j)));
    }
  }
  for(int i = 0; i < m; ++i)
    for(int j = 0; j < n; ++j) {
      double ad = f.is_constant() ? 0.0 : f.jacobian()(i, j);
      BOOST_CHECK_MESSAGE(std::abs(ad - fd(i, j)) <= Rel_tol * scale + 1e-10,
                          Msg << ": d f(" << i << ") / d x(" << j << ") is "
                              << ad << ", finite difference gives "
                              << fd(i, j));
    }
  return scale;
}

} // namespace GeoCal
