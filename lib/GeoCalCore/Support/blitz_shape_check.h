#pragma once
#include "geocal_exception.h"
#include <blitz/array.h>
#include <source_location>

namespace GeoCal {
//-----------------------------------------------------------------------
/// Throw an Exception unless the blitz arrays A and B have the same
/// shape. A blitz expression of two arrays reads them both over the
/// shape of the first, so arrays of different shapes read outside the
/// smaller one (a function taking several arrays from python should
/// check them with this). The message names the caller's function.
//-----------------------------------------------------------------------

template<class T1, class T2, int D>
inline void
same_shape_check(const blitz::Array<T1, D>& A, const blitz::Array<T2, D>& B,
                 std::source_location Loc = std::source_location::current())
{
  if(blitz::all(A.shape() == B.shape()))
    return;
  Exception e("", Loc);
  e << "Arrays need to be the same shape in " << Loc.function_name() << ": "
    << A.shape() << " and " << B.shape();
  throw e;
}

//-----------------------------------------------------------------------
/// Throw an Exception unless A, B and C have the same shape.
//-----------------------------------------------------------------------

template<class T1, class T2, class T3, int D>
inline void
same_shape_check(const blitz::Array<T1, D>& A, const blitz::Array<T2, D>& B,
                 const blitz::Array<T3, D>& C,
                 std::source_location Loc = std::source_location::current())
{
  same_shape_check(A, B, Loc);
  same_shape_check(A, C, Loc);
}
}
