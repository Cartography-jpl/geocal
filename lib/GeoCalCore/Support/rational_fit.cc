#include "rational_fit.h"
#include "geocal_eigen.h"
#include "geocal_exception.h"
#include "geocal_linear_algebra.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

using namespace GeoCal;
using namespace blitz;

//-----------------------------------------------------------------------
/// Linear least squares for Jac c = Lhs with a ridge on the last
/// Number_denominator coefficients (the denominator's): minimizes
/// |Jac c - Lhs|^2 / n + Lambda^2 |c_den|^2, n the number of rows. See
/// rational_fit.h for the method and its source.
//-----------------------------------------------------------------------

blitz::Array<double, 1>
RationalFit::ridge_least_squares(const blitz::Array<double, 2>& Jac,
                                 const blitz::Array<double, 1>& Lhs,
                                 int Number_denominator, double Lambda)
{
  if(Number_denominator < 0 || Number_denominator > Jac.cols())
    throw Exception("Number_denominator out of range in ridge_least_squares");
  if(Lambda <= 0 || Number_denominator == 0)
    return linear_least_squares(Jac, Lhs);
  int n = Jac.rows();
  int nd = Number_denominator;
  Array<double, 2> a(n + nd, Jac.cols());
  Array<double, 1> b(n + nd);
  a = 0;
  b = 0;
  a(Range(0, n - 1), Range::all()) = Jac;
  b(Range(0, n - 1)) = Lhs;
  double r = std::sqrt(static_cast<double>(n)) * Lambda;
  for(int j = 0; j < nd; ++j)
    a(n + j, Jac.cols() - nd + j) = r;
  return linear_least_squares(a, b);
}

namespace {
double max_abs(const blitz::Array<double, 1>& E)
{
  double res = 0;
  for(double v : E) {
    if(!std::isfinite(v))
      return std::numeric_limits<double>::infinity();
    res = std::max(res, std::abs(v));
  }
  return res;
}

// The next lambda of the search
double next_lambda(double Lambda)
{
  return std::min(Lambda * 10, RationalFit::max_lambda);
}
} // namespace

double RationalFit::Result::max_abs_error() const
{
  return max_abs(error);
}

double RationalFit::Result::rms_error() const
{
  if(error.rows() == 0)
    return 0;
  return std::sqrt(blitz::sum(error * error) / error.rows());
}

double RationalFit::Result::mean_error() const
{
  if(error.rows() == 0)
    return 0;
  return blitz::sum(error) / error.rows();
}

//-----------------------------------------------------------------------
/// The regularized fit (rational_fit.h): starting at Lambda_start,
/// lambda is multiplied by 10 until Has_pole is false (at most
/// max_lambda), then for number_decade_past_pole_free more decades,
/// and the pole free lambda with the smallest maximum absolute
/// Validation_error is chosen. If Validation_error is empty, the first
/// pole free lambda is chosen. If no lambda up to max_lambda is pole
/// free, the result has pole_free false and the last fit. With no
/// denominator coefficients there is nothing to regularize: an
/// ordinary least squares fit.
//-----------------------------------------------------------------------

RationalFit::Result RationalFit::fit(const blitz::Array<double, 2>& Jac,
                                     const blitz::Array<double, 1>& Lhs,
                                     int Number_denominator,
                                     double Lambda_start,
                                     const PoleCheck& Has_pole,
                                     const ValidationError& Validation_error)
{
  Result res;
  if(Number_denominator == 0) {
    res.coefficient.reference(linear_least_squares(Jac, Lhs));
    res.lambda = 0;
    res.pole_free = !Has_pole(res.coefficient);
    if(Validation_error)
      res.error.reference(Validation_error(res.coefficient));
    return res;
  }
  std::optional<Result> best;
  double first_pole_free = -1;
  double lam = std::min(Lambda_start, max_lambda);
  while(true) {
    Array<double, 1> c = ridge_least_squares(Jac, Lhs, Number_denominator, lam);
    if(!Has_pole(c)) {
      Result r;
      r.coefficient.reference(c);
      r.lambda = lam;
      r.pole_free = true;
      if(Validation_error)
        r.error.reference(Validation_error(c));
      if(first_pole_free < 0)
        first_pole_free = lam;
      if(!best || r.max_abs_error() < best->max_abs_error())
        best = r;
      if(!Validation_error)
        break;
    } else if(!best) {
      // Keep the last fit, in case none is pole free
      res.coefficient.reference(c);
      res.lambda = lam;
    }
    if(first_pole_free > 0 &&
       lam >= first_pole_free * std::pow(10.0, number_decade_past_pole_free) *
                  (1 - 1e-9))
      break;
    if(lam >= max_lambda)
      break;
    lam = next_lambda(lam);
  }
  if(best)
    return *best;
  res.pole_free = false;
  if(Validation_error)
    res.error.reference(Validation_error(res.coefficient));
  return res;
}

//-----------------------------------------------------------------------
/// The regularized fit when there are no validation points apart from
/// the fit data (fit_data of the RSM, Rpc::fit_all): one row in 5 (row
/// index 2 modulo 5) is held out. The lambda is chosen as in fit, fitting
/// the other rows and with the errors at the held out rows (Row_error)
/// as validation; then all the rows are fitted with that lambda (if
/// that fit has a pole, lambda is increased by 10 until it doesn't, up
/// to max_lambda). The result's error is the held out rows' error of
/// the fit that chose lambda. With fewer than 5 rows, or fewer rows
/// left than twice the number of coefficients, nothing is held out: the
/// first pole free lambda, and the error at the fit data.
//-----------------------------------------------------------------------

RationalFit::Result
RationalFit::fit_hold_out(const blitz::Array<double, 2>& Jac,
                          const blitz::Array<double, 1>& Lhs,
                          int Number_denominator, double Lambda_start,
                          const PoleCheck& Has_pole, const RowError& Row_error)
{
  int n = Jac.rows();
  std::vector<int> train, hold;
  for(int i = 0; i < n; ++i)
    (i % 5 == 2 ? hold : train).push_back(i);
  const RowError& row_errors = Row_error;
  if(hold.empty() || static_cast<int>(train.size()) < 2 * Jac.cols()) {
    std::vector<int> all(static_cast<std::size_t>(n));
    for(int i = 0; i < n; ++i)
      all[static_cast<std::size_t>(i)] = i;
    Result res = fit(Jac, Lhs, Number_denominator, Lambda_start, Has_pole,
                     ValidationError());
    res.error.reference(row_errors(res.coefficient, all));
    return res;
  }
  Array<double, 2> jt(static_cast<int>(train.size()), Jac.cols());
  Array<double, 1> lt(static_cast<int>(train.size()));
  for(int k = 0; k < jt.rows(); ++k) {
    int i = train[static_cast<std::size_t>(k)];
    jt(k, Range::all()) = Jac(i, Range::all());
    lt(k) = Lhs(i);
  }
  Result rt =
      fit(jt, lt, Number_denominator, Lambda_start, Has_pole,
          [&](const Array<double, 1>& C) { return row_errors(C, hold); });
  Result res;
  res.error.reference(rt.error);
  double lam = rt.lambda;
  while(true) {
    res.coefficient.reference(
        ridge_least_squares(Jac, Lhs, Number_denominator, lam));
    res.lambda = lam;
    res.pole_free = !Has_pole(res.coefficient);
    if(res.pole_free || Number_denominator == 0 || lam >= max_lambda)
      break;
    lam = next_lambda(lam);
  }
  return res;
}

//-----------------------------------------------------------------------
/// Constructor. Jac is the fit matrix (one row per fit point, the
/// numerator coefficients' columns first and the last
/// Number_denominator columns the denominator's), Image_scale the half
/// size in pixels of the image coordinate fitted (the line or sample
/// scale), Lambda the ridge regularization (0 for none).
//-----------------------------------------------------------------------

FitConditioning::FitConditioning(const blitz::Array<double, 2>& Jac,
                                 int Number_denominator, double Image_scale,
                                 double Lambda, double Tolerance_pixel)
  : tol_(Tolerance_pixel), lambda_(Lambda)
{
  if(Number_denominator < 0 || Number_denominator > Jac.cols())
    throw Exception("Number_denominator out of range in FitConditioning");
  if(Jac.rows() == 0 || Jac.cols() == 0)
    throw Exception("FitConditioning needs a fit matrix with rows and columns");
  Eigen::MatrixXd a = to_eigen(Jac);
  if(!a.allFinite())
    throw Exception("FitConditioning was given a NaN or infinite value");
  auto n = a.rows();
  auto m = a.cols();
  int nd = Number_denominator;
  bool ridge = (Lambda > 0 && nd > 0);
  Eigen::MatrixXd as(n + (ridge ? nd : 0), m);
  as.setZero();
  double sqrt_n = std::sqrt(static_cast<double>(n));
  for(Eigen::Index j = 0; j < m; ++j) {
    double d = std::sqrt(a.col(j).squaredNorm() / static_cast<double>(n));
    if(d == 0)
      d = 1;
    as.col(j).head(n) = a.col(j) / (d * sqrt_n);
    if(ridge && j >= m - nd)
      as(n + (j - (m - nd)), j) = Lambda / d;
  }
  Eigen::JacobiSVD<Eigen::MatrixXd> svd(as, Eigen::ComputeThinV);
  const Eigen::VectorXd& s = svd.singularValues();
  const Eigen::MatrixXd& v = svd.matrixV();
  sv_.resize(static_cast<int>(s.size()));
  for(Eigen::Index i = 0; i < s.size(); ++i) {
    double spx = s(i) * Image_scale;
    sv_(static_cast<int>(i)) = spx;
    if(spx < tol_) {
      ++nflat_;
      if(nd > 0 && v.col(i).tail(nd).squaredNorm() > 0.01)
        ++nflat_den_;
    }
  }
  // A matrix with fewer rows than columns has flat directions that the
  // thin SVD doesn't list
  if(as.rows() < m) {
    nflat_ += static_cast<int>(m - as.rows());
  }
}

double FitConditioning::condition_number() const
{
  if(sv_.rows() == 0 || smallest_pixel() <= 0)
    return std::numeric_limits<double>::infinity();
  return sv_(0) / smallest_pixel();
}

void FitConditioning::print(std::ostream& Os) const
{
  Os << "FitConditioning:\n"
     << "  Number singular values:   " << sv_.rows() << "\n"
     << "  Smallest (pixel):         " << smallest_pixel() << "\n"
     << "  Condition number:         " << condition_number() << "\n"
     << "  Tolerance (pixel):        " << tol_ << "\n"
     << "  Lambda:                   " << lambda_ << "\n"
     << "  Number flat:              " << nflat_ << "\n"
     << "  Number flat denominator:  " << nflat_den_ << "\n";
}
