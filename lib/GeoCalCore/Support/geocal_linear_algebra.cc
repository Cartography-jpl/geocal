#include "geocal_linear_algebra.h"
#include "geocal_eigen.h"
#include "geocal_exception.h"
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
