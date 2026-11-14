#pragma once
#include <blitz/array.h>

namespace GeoCal {
//-----------------------------------------------------------------------
/// Return In if it is contiguous in C order (so its data() can be
/// handed to code expecting a plain C array), otherwise a C ordered
/// copy of it. The returned array has In's shape, with base 0 for a
/// copy.
//-----------------------------------------------------------------------

template<class T, int D>
inline blitz::Array<T, D> to_c_order_const(const blitz::Array<T, D>& In)
{
  bool is_ok = In.isStorageContiguous();
  for(int i = 0; i < D; ++i)
    if(In.ordering(i) != D - i - 1 || !In.isRankStoredAscending(i))
      is_ok = false;
  if(is_ok)
    return In;
  blitz::Array<T, D> res(In.shape());
  res = In;
  return res;
}
}
