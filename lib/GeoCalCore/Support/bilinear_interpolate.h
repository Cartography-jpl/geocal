#pragma once

namespace GeoCal {
//-----------------------------------------------------------------------
/// Bilinear interpolation at fractional Line and Sample of the values
/// Get(i, j) (i, j int), no range check: the one formula used by
/// RasterImage::unchecked_interpolate and the readers.
//-----------------------------------------------------------------------

template<class F>
inline double bilinear_interpolate(const F& Get, double Line, double Sample)
{
  int i = static_cast<int>(Line);
  int j = static_cast<int>(Sample);
  double t1 = Get(i, j);
  double t2 = Get(i, j + 1);
  double t3 = Get(i + 1, j);
  double t4 = Get(i + 1, j + 1);
  double t5 = t1 + (t2 - t1) * (Sample - j);
  double t6 = t3 + (t4 - t3) * (Sample - j);
  return t5 + (t6 - t5) * (Line - i);
}
} // namespace GeoCal
