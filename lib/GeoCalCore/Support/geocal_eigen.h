#pragma once
// Conversion between blitz::Array and Eigen, for geocal's own .cc files.
// Not installed: Eigen stays out of geocal's public headers, so code using
// geocal doesn't need it.
#include <Eigen/Dense>
#include <blitz/array.h>

namespace GeoCal {
//-----------------------------------------------------------------------
/// Copy a blitz matrix (any strides and base) to an Eigen matrix.
//-----------------------------------------------------------------------

inline Eigen::MatrixXd to_eigen(const blitz::Array<double, 2>& A)
{
  Eigen::MatrixXd res(A.rows(), A.cols());
  for(int i = 0; i < A.rows(); ++i)
    for(int j = 0; j < A.cols(); ++j)
      res(i, j) = A(A.lbound(0) + i, A.lbound(1) + j);
  return res;
}

//-----------------------------------------------------------------------
/// Copy a blitz vector (any stride and base) to an Eigen vector.
//-----------------------------------------------------------------------

inline Eigen::VectorXd to_eigen(const blitz::Array<double, 1>& V)
{
  Eigen::VectorXd res(V.rows());
  for(int i = 0; i < V.rows(); ++i)
    res(i) = V(V.lbound(0) + i);
  return res;
}

//-----------------------------------------------------------------------
/// Copy an Eigen matrix to a new blitz matrix.
//-----------------------------------------------------------------------

inline blitz::Array<double, 2> to_blitz(const Eigen::MatrixXd& A)
{
  blitz::Array<double, 2> res(static_cast<int>(A.rows()),
                              static_cast<int>(A.cols()));
  for(int i = 0; i < res.rows(); ++i)
    for(int j = 0; j < res.cols(); ++j)
      res(i, j) = A(i, j);
  return res;
}

//-----------------------------------------------------------------------
/// Copy an Eigen vector to a new blitz vector.
//-----------------------------------------------------------------------

inline blitz::Array<double, 1> to_blitz(const Eigen::VectorXd& V)
{
  blitz::Array<double, 1> res(static_cast<int>(V.rows()));
  for(int i = 0; i < res.rows(); ++i)
    res(i) = V(i);
  return res;
}

//-----------------------------------------------------------------------
/// True if the LU decomposition has a zero pivot, i.e. the matrix is
/// exactly singular. (This is the check GSL's LU solve and invert made,
/// which geocal reported as an error.)
//-----------------------------------------------------------------------

inline bool lu_singular(const Eigen::PartialPivLU<Eigen::MatrixXd>& Lu)
{
  return (Lu.matrixLU().diagonal().array() == 0.0).any();
}
}
