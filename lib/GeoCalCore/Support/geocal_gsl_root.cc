#include "geocal_gsl_root.h"
#include "geocal_eigen.h"
#include "geocal_exception.h"
#include <unsupported/Eigen/NonLinearOptimization>
#include <boost/math/tools/roots.hpp>
using namespace GeoCal;
using namespace blitz;

namespace {
//-----------------------------------------------------------------------
// Adapter from a VFunctor (with or without a Jacobian) to the functor
// Eigen's HybridNonLinearSolver wants. It also holds the stopping test:
// we stop at the first point (other than the starting guess) where the
// sum of the absolute values of the function is less than Residual.
// This is the test GSL's gsl_multiroot_test_residual made, which geocal
// used before. The callers ask for a coarse residual (e.g., 0.1 pixel)
// and get a point that meets it, as with GSL, rather than one refined
// to machine precision. Returning -1 tells the Eigen solver to stop.
//-----------------------------------------------------------------------

class EigenAdapter {
public:
  EigenAdapter(const GeoCal::VFunctor& F, double Residual)
    : f(F), fd(dynamic_cast<const GeoCal::VFunctorWithDerivative*>(&F)),
      residual(Residual)
  {
  }
  // const, as Eigen's finite difference Jacobian calls it through a const
  // reference; the stopping state is mutable.
  int operator()(const Eigen::VectorXd& X, Eigen::VectorXd& Fvec) const
  {
    Fvec = to_eigen(f(to_blitz(X)));
    if(Fvec.size() != X.size())
      throw GeoCal::Exception(
          "root needs a function with as many values as variables");
    ++nevaluation;
    if(nevaluation > 1 && Fvec.cwiseAbs().sum() < residual) {
      solution = X;
      found = true;
      return -1;
    }
    return 0;
  }
  int df(const Eigen::VectorXd& X, Eigen::MatrixXd& Jac) const
  {
    Jac = to_eigen(fd->df(to_blitz(X)));
    return 0;
  }
  const GeoCal::VFunctor& f;
  const GeoCal::VFunctorWithDerivative* fd;
  double residual;
  mutable int nevaluation = 0;
  mutable bool found = false;
  mutable Eigen::VectorXd solution;
};

//-----------------------------------------------------------------------
// Powell's hybrid method (MINPACK hybrd/hybrj, as GSL's hybrids and
// hybridsj were), with the Jacobian if F has one and finite differences
// otherwise.
//-----------------------------------------------------------------------

blitz::Array<double, 1> hybrid_root(const GeoCal::VFunctor& F,
                                    const blitz::Array<double, 1>& Initial,
                                    double Residual)
{
  using namespace Eigen::HybridNonLinearSolverSpace;
  EigenAdapter adapter(F, Residual);
  Eigen::HybridNonLinearSolver<EigenAdapter> solver(adapter);
  // No stop on step size: we stop on the residual (in the adapter).
  solver.parameters.xtol = 0;
  // GSL allowed 1000 iterations; this is a bound on function evaluations.
  solver.parameters.maxfev = 1000 * (Initial.rows() + 1);
  Eigen::VectorXd x = to_eigen(Initial);
  Status status =
      adapter.fd ? solver.solveInit(x) : solver.solveNumericalDiffInit(x);
  if(status != UserAsked && status != ImproperInputParameters)
    for(int i = 0; i < 1000 && status == Running; ++i)
      status = adapter.fd ? solver.solveOneStep(x)
                          : solver.solveNumericalDiffOneStep(x);
  if(adapter.found)
    return to_blitz(adapter.solution);
  // An exact root (the residual test is strict, so a zero residual at
  // the starting guess or in the solver's own test ends up here).
  if(status == RelativeErrorTooSmall && solver.fvec.cwiseAbs().sum() < Residual)
    return to_blitz(x);
  GeoCal::ConvergenceFailure e;
  e << "root didn't find a solution (Eigen HybridNonLinearSolver status "
    << static_cast<int>(status) << ")";
  throw e;
}
} // namespace

//-----------------------------------------------------------------------
/// This finds the root of a Vector -> Vector function, without a
/// Jacobian available (finite differences are used instead). The
/// size of the input and output Vector should be the same (i.e., same
/// number of equations as we have variables). We stop at the first
/// point found where the sum of the absolute values of F is less than
/// Residual.
///
/// If we can't find a solution, we throw a ConvergenceFailure
/// exception.
//-----------------------------------------------------------------------

blitz::Array<double, 1> GeoCal::root(const VFunctor& F,
                                     const blitz::Array<double, 1>& Initial,
                                     double Residual)
{
  return hybrid_root(F, Initial, Residual);
}

//-----------------------------------------------------------------------
/// This finds the root of a Vector -> Vector function, using its
/// Jacobian. The size of the input and output Vector should be the
/// same (i.e., same number of equations as we have variables). We stop
/// at the first point found where the sum of the absolute values of F
/// is less than Residual.
///
/// If we can't find a solution, we throw a ConvergenceFailure
/// exception.
//-----------------------------------------------------------------------

blitz::Array<double, 1> GeoCal::root(const VFunctorWithDerivative& F,
                                     const blitz::Array<double, 1>& Initial,
                                     double Residual)
{
  return hybrid_root(F, Initial, Residual);
}

//-----------------------------------------------------------------------
/// This finds the root of a Double -> Double function, without a
/// derivative available.  The solution found is in the bracketed
/// range Xmin <= X <= Xmax. We find a solution when we have bracketed
/// it within a range xlow, xhigh, with xhigh - xlow < Eps.
///
/// If we can't find a solution, we throw a ConvergenceFailure
/// exception.
//-----------------------------------------------------------------------

class StoppingCriteria {
public:
  StoppingCriteria(double Eps, double Eps_abs) : eps(Eps), eps_abs(Eps_abs) {}
  bool operator()(double a, double b) const
  {
    return fabs(a - b) < eps_abs + eps * std::min(fabs(a), fabs(b));
  }
private:
  double eps, eps_abs;
};

class FWrap {
public:
  explicit FWrap(const DFunctor& F) : f(F) {}
  double operator()(double x) const { return f(x); }
private:
  const DFunctor& f;
};

double GeoCal::root(const DFunctor& F, double Xmin, double Xmax, double Eps,
                    double Eps_abs)
{
  // A bracket of zero width is fine if it is the root (e.g., a caller
  // whose starting guess is already the solution). toms748_solve rejects
  // it, so handle it here.
  if(Xmin == Xmax && F(Xmin) == 0)
    return Xmin;
  StoppingCriteria c(Eps, Eps_abs);
  boost::uintmax_t max_iter = 1000;
  std::pair<double, double> res =
      boost::math::tools::toms748_solve(FWrap(F), Xmin, Xmax, c, max_iter);
  if(max_iter == 1000) {
    ConvergenceFailure e;
    e << "toms748_solve exceeded the maximum number of iterations";
    throw e;
  }
  return (res.first + res.second) / 2;
}

//-----------------------------------------------------------------------
/// This finds the root of a function, and propagates the derivative
/// of the solution with respect to any parameters in the function
/// (i.e., we *aren't* talking about the derivative wrt X here).
//-----------------------------------------------------------------------

AutoDerivative<double>
GeoCal::root_with_derivative(const DFunctorWithDerivative& F, double Xmin,
                             double Xmax, double Eps, double Eps_abs)
{
  double xroot = root(F, Xmin, Xmax, Eps, Eps_abs);
  Array<double, 1> grad = F.f_with_derivative(xroot).gradient();
  grad /= -F.df(xroot);
  return AutoDerivative<double>(xroot, grad);
}

//-----------------------------------------------------------------------
/// This will find a (possible empty) list of roots of a function,
/// where the roots have a seperation of at least the supplied minimum
/// separation.
///
/// This function is useful for finding roots when you don't know how
/// many solutions there are in the given range. It will find all
/// roots, provided that they have a seperation larger then
/// Root_minimum_spacing, and return the list of solutions. This list
/// is ordered from smallest to greatest.
///
/// This function works by sampling the Functor with a spacing of
/// Root_minimum_spacing. If the function changes sign between one
/// spacing and the next, the routine root is called between those
/// spacings and the results is added to the root list.
///
/// This will not finds roots that are closer together then the
/// supplied minimum spacing. (Limitation)
//-----------------------------------------------------------------------

std::vector<double> GeoCal::root_list(const DFunctor& F, double Xmin,
                                      double Xmax, double Root_minimum_spacing,
                                      double Eps)
{
  range_max_check(Xmin, Xmax);
  range_max_check(0.0, Root_minimum_spacing);
  std::vector<double> res;
  double a = Xmin;
  double last_root = a - 10 * Eps;
  // Last root found.
  for(int i = 1; Xmin + i * Root_minimum_spacing < Xmax; ++i) {
    double b = Xmin + i * Root_minimum_spacing;
    if(F(a) * F(b) <= 0.0) {
      double rt = root(F, a, b, Eps);
      if(fabs(rt - last_root) > Eps) {
        // Reject root if it is too close to
        // the last root. We have trouble
        // finding roots twice near the boundary
        // [a, b] & [b, c] with rt close to b
        res.push_back(rt);
        last_root = rt;
      }
    }
    a = b;
  }
  if(F(a) * F(Xmax) <= 0.0) {
    double rt = root(F, a, Xmax, Eps);
    if(fabs(rt - last_root) > Eps) {
      // Reject root if it is too close to
      // the last root. We have trouble
      // finding roots twice near the boundary
      // [a, b] & [b, c] with rt close to b
      res.push_back(rt);
      last_root = rt;
    }
  }
  return res;
}

//-----------------------------------------------------------------------
/// \ingroup GSL
/// This will find a (possible empty) list of roots of a function,
/// where the roots have a seperation of at least the supplied minimum
/// separation.
///
/// This function is useful for finding roots when you don't know how
/// many solutions there are in the given range. It will find all
/// roots, provided that they have a seperation larger then
/// Root_minimum_spacing, and return the list of solutions. This list
/// is ordered from smallest to greatest.
///
/// This function works by sampling the Functor with a spacing of
/// Root_minimum_spacing. If the function changes sign between one
/// spacing and the next, the routine root is called between those
/// spacings and the results is added to the root list.
///
/// This will not finds roots that are closer together then the
/// supplied minimum spacing. (Limitation)
//-----------------------------------------------------------------------

std::vector<AutoDerivative<double>>
GeoCal::root_list(const DFunctorWithDerivative& F, double Xmin, double Xmax,
                  double Root_minimum_spacing, double Eps)
{
  range_max_check(Xmin, Xmax);
  range_max_check(0.0, Root_minimum_spacing);
  std::vector<AutoDerivative<double>> res;
  double a = Xmin;
  double last_root = a - 10 * Eps;
  // Last root found.
  for(int i = 1; Xmin + i * Root_minimum_spacing < Xmax; ++i) {
    double b = Xmin + i * Root_minimum_spacing;
    if(F(a) * F(b) <= 0.0) {
      AutoDerivative<double> rt = root_with_derivative(F, a, b, Eps);
      if(fabs(rt.value() - last_root) > Eps) {
        // Reject root if it is too close to
        // the last root. We have trouble
        // finding roots twice near the boundary
        // [a, b] & [b, c] with rt close to b
        res.push_back(rt);
        last_root = rt.value();
      }
    }
    a = b;
  }
  if(F(a) * F(Xmax) <= 0.0) {
    AutoDerivative<double> rt = root_with_derivative(F, a, Xmax, Eps);
    if(fabs(rt.value() - last_root) > Eps) {
      // Reject root if it is too close to
      // the last root. We have trouble
      // finding roots twice near the boundary
      // [a, b] & [b, c] with rt close to b
      res.push_back(rt);
      last_root = rt.value();
    }
  }
  return res;
}
