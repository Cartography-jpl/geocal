#include "geocal_linear_algebra.h"
#include "geocal_eigen.h"
#include "geocal_exception.h"
#include <cmath>
#include <limits>
using namespace GeoCal;

//-----------------------------------------------------------------------
/// Invert a square matrix, using an LU decomposition with partial
/// pivoting. Throws an Exception if the matrix isn't square or is
/// singular.
//-----------------------------------------------------------------------

blitz::Array<double, 2> GeoCal::invert(const blitz::Array<double, 2>& A)
{
  if(A.rows() != A.cols())
    throw Exception("Matrix needs to be square");
  Eigen::PartialPivLU<Eigen::MatrixXd> lu(to_eigen(A));
  if(lu_singular(lu))
    throw Exception("Matrix is singular, can't invert it");
  Eigen::MatrixXd inv = lu.inverse();
  return to_blitz(inv);
}

namespace {
//-----------------------------------------------------------------------
// Least squares solution of A c = b, for weighted rows already scaled by
// the square root of the weight. This is what GSL's gsl_multifit_linear
// did, which geocal used before: the columns are scaled by powers of 2
// to similar norms, then a singular value decomposition, with singular
// values below machine epsilon times the largest treated as zero. So a
// rank deficient system gives the minimum norm solution.
//-----------------------------------------------------------------------

Eigen::VectorXd lsq_solve(Eigen::MatrixXd A, const Eigen::VectorXd& B)
{
  // Eigen's SVD of an empty matrix crashes, and with a NaN or infinity it
  // stops and solve() returns zeros, where GSL returned NaN.
  if(A.rows() == 0 || A.cols() == 0)
    throw GeoCal::Exception(
        "linear_least_squares needs at least one row and one column");
  if(!A.allFinite() || !B.allFinite())
    throw GeoCal::Exception(
        "linear_least_squares was given a NaN or infinite value");
  Eigen::VectorXd d(A.cols());
  for(Eigen::Index j = 0; j < A.cols(); ++j) {
    double s = A.col(j).norm();
    double f = 1;
    if(s != 0 && std::isfinite(s)) {
      while(s > 1.0) {
        s /= 2;
        f *= 2;
      }
      while(s < 0.5) {
        s *= 2;
        f /= 2;
      }
    }
    d(j) = f;
    A.col(j) /= f;
  }
  Eigen::JacobiSVD<Eigen::MatrixXd> svd(A, Eigen::ComputeThinU |
                                               Eigen::ComputeThinV);
  svd.setThreshold(std::numeric_limits<double>::epsilon());
  if(svd.info() != Eigen::Success)
    throw GeoCal::Exception(
        "The singular value decomposition in linear_least_squares failed");
  Eigen::VectorXd c = svd.solve(B);
  return c.cwiseQuotient(d);
}

void check_size(const blitz::Array<double, 2>& X,
                const blitz::Array<double, 1>& Y)
{
  if(X.rows() != Y.rows())
    throw GeoCal::Exception(
        "X and Y need the same number of rows in linear_least_squares");
}
} // namespace

//-----------------------------------------------------------------------
/// Linear least squares: the coefficients C that minimize
/// |Y - X C|^2. If Chisq isn't null, it is set to that sum of squared
/// residuals at the solution. A rank deficient X gives the minimum norm
/// solution.
//-----------------------------------------------------------------------

blitz::Array<double, 1>
GeoCal::linear_least_squares(const blitz::Array<double, 2>& X,
                             const blitz::Array<double, 1>& Y, double* Chisq)
{
  check_size(X, Y);
  Eigen::MatrixXd x = to_eigen(X);
  Eigen::VectorXd y = to_eigen(Y);
  Eigen::VectorXd c = lsq_solve(x, y);
  if(Chisq)
    *Chisq = (y - x * c).squaredNorm();
  return to_blitz(c);
}

//-----------------------------------------------------------------------
/// Weighted linear least squares: the coefficients C that minimize
/// sum_i W_i (Y - X C)_i^2. W are weights, e.g. 1 / sigma^2, and must
/// not be negative. If Chisq isn't null, it is set to that weighted sum
/// at the solution.
//-----------------------------------------------------------------------

blitz::Array<double, 1>
GeoCal::linear_least_squares(const blitz::Array<double, 2>& X,
                             const blitz::Array<double, 1>& W,
                             const blitz::Array<double, 1>& Y, double* Chisq)
{
  check_size(X, Y);
  if(W.rows() != Y.rows())
    throw Exception(
        "W and Y need the same number of rows in linear_least_squares");
  if(blitz::any(W < 0))
    throw Exception("Weights can't be negative in linear_least_squares");
  Eigen::MatrixXd x = to_eigen(X);
  Eigen::VectorXd y = to_eigen(Y);
  Eigen::VectorXd sw = to_eigen(W).array().sqrt();
  Eigen::VectorXd c = lsq_solve(sw.asDiagonal() * x, sw.asDiagonal() * y);
  if(Chisq)
    *Chisq = (to_eigen(W).array() * (y - x * c).array().square()).sum();
  return to_blitz(c);
}
