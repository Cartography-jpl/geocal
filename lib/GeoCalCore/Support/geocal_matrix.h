#pragma once
#include "geocal_exception.h"
#include <array>
#include <boost/math/quaternion.hpp>
#include <cmath>

namespace GeoCal {
/** \defgroup Matrix Minor support for matrices 
* This provides some minor support for matrices. This is not meant to
* be anything close to a full matrix library - we would get a
* third party library for that. This supplies some basic functionality
* when we don't want to worry about using and depending on a full
* library. 
*
* This is primarily intended for small fixed size matrices. For
* larger matrices the library blitz++ supplies a full library and very
* good performance. For small fixed size matrices, these functions
* will be a little faster than blitz++.
* @{
*/

//-----------------------------------------------------------------------
/// A small fixed size square matrix, indexed m[row][column] like the C
/// array it replaces.
//-----------------------------------------------------------------------

template<class T, std::size_t D> using Matrix = std::array<std::array<T, D>, D>;

//-----------------------------------------------------------------------
/// A matrix (or any R x C std::array of std::array) as the C array
/// T[R][C] it has the layout of: for C libraries that take one
/// (SPICE's SpiceDouble[3][3], or [][3] for a list of vectors), and to
/// serialize it in the format archives written when the matrix was a C
/// array have.
//-----------------------------------------------------------------------

template<class T, std::size_t C, std::size_t R>
inline auto& as_c_array(std::array<std::array<T, C>, R>& M)
{
  static_assert(sizeof(M) == R * C * sizeof(T));
  // NOLINTNEXTLINE(modernize-avoid-c-arrays): the C array type is the point
  return *reinterpret_cast<T(*)[R][C]>(M.data());
}

//-----------------------------------------------------------------------
/// Same for a vector: the std::array as the C array T[N] (for archives
/// written when it was one).
//-----------------------------------------------------------------------

template<class T, std::size_t N> inline auto& as_c_array(std::array<T, N>& V)
{
  // NOLINTNEXTLINE(modernize-avoid-c-arrays): the C array type is the point
  return *reinterpret_cast<T(*)[N]>(V.data());
}

//-----------------------------------------------------------------------
/// Multiply a fixed size matrix with a vector. On exit res = m * x
//-----------------------------------------------------------------------

template<class T, std::size_t D>
inline void mul(const Matrix<T, D>& m, const std::array<T, D>& x,
                std::array<T, D>& res)
{
  for(std::size_t i = 0; i < D; ++i) {
    res[i] = 0;
    for(std::size_t j = 0; j < D; ++j)
      res[i] += m[i][j] * x[j];
  }
}

//-----------------------------------------------------------------------
/// Cross product
//-----------------------------------------------------------------------

template<class T>
inline void cross(const std::array<T, 3>& x, const std::array<T, 3>& y,
                  std::array<T, 3>& res)
{
  res[0] = x[1] * y[2] - x[2] * y[1];
  res[1] = x[2] * y[0] - x[0] * y[2];
  res[2] = x[0] * y[1] - x[1] * y[0];
}

//-----------------------------------------------------------------------
/// Multiply a transpose of a fixed size matrix with a vector. On exit
/// res = m^t * x
//-----------------------------------------------------------------------

template<class T, std::size_t D>
inline void mul_t(const Matrix<T, D>& m, const std::array<T, D>& x,
                  std::array<T, D>& res)
{
  for(std::size_t i = 0; i < D; ++i) {
    res[i] = 0;
    for(std::size_t j = 0; j < D; ++j)
      res[i] += m[j][i] * x[j];
  }
}

//-----------------------------------------------------------------------
/// Dot product of two arrays.
//-----------------------------------------------------------------------

template<class T, std::size_t D>
inline T dot(const std::array<T, D>& A, const std::array<T, D>& B)
{
  T res = 0;
  for(std::size_t i = 0; i < D; ++i)
    res += A[i] * B[i];
  return res;
}

//-----------------------------------------------------------------------
/// Norm of a array.
//-----------------------------------------------------------------------

template<class T, std::size_t D> inline T norm(const std::array<T, D>& A)
{
  return sqrt(dot(A, A));
}

//-----------------------------------------------------------------------
/// Normalize a vector so it has length of 1.
//-----------------------------------------------------------------------

template<class T, std::size_t D> inline void normalize(std::array<T, D>& A)
{
  T u = norm(A);
  for(std::size_t i = 0; i < D; ++i)
    A[i] /= u;
}

/** @} */
}
