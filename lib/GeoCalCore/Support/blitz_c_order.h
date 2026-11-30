#pragma once
#include "blitz_mdspan.h"
#include <blitz/array.h>

namespace GeoCal {
//-----------------------------------------------------------------------
/// Return In if it is contiguous in C order (so its data() can be
/// handed to code expecting a plain C array), otherwise a C ordered
/// copy of it. The returned array has In's shape, with base 0 for a
/// copy. The test is on the strides (is_c_contiguous): an array from
/// python has blitz's C ordering() whatever its layout, so a Fortran
/// order or transposed numpy array was taken for C order (Phase 10
/// finding 115).
//-----------------------------------------------------------------------

template<class T, int D>
inline blitz::Array<T, D> to_c_order_const(const blitz::Array<T, D>& In)
{
  if(is_c_contiguous(In))
    return In;
  blitz::Array<T, D> res(In.shape());
  res = In;
  return res;
}
}
