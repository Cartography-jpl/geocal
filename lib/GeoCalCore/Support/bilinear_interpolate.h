#pragma once
#include <algorithm>

namespace GeoCal {
//-----------------------------------------------------------------------
/// Bilinear interpolation at fractional Line and Sample of the values
/// Get(i, j) (i, j int), no range check: the one formula used by
/// RasterImage::unchecked_interpolate and the readers.
///
/// A neighbour with a weight of 0 isn't read, so a whole Line or Sample
/// reads only that row or column: the last pixel centre (number_line()
/// - 1) can be interpolated without reading past the end (Phase 11
/// decision D2, see RasterImage).
//-----------------------------------------------------------------------

template<class F>
inline double bilinear_interpolate(const F& Get, double Line, double Sample)
{
  int i = static_cast<int>(Line);
  int j = static_cast<int>(Sample);
  double fl = Line - i;
  double fs = Sample - j;
  double t1 = Get(i, j);
  double t5 = t1;
  if(fs != 0.0)
    t5 = t1 + (Get(i, j + 1) - t1) * fs;
  if(fl == 0.0)
    return t5;
  double t3 = Get(i + 1, j);
  double t6 = t3;
  if(fs != 0.0)
    t6 = t3 + (Get(i + 1, j + 1) - t3) * fs;
  return t5 + (t6 - t5) * fl;
}

//-----------------------------------------------------------------------
/// The pixel convention (Phase 11 decision D2, see RasterImage): pixel
/// i covers [i - 0.5, i + 0.5), so an image of Number_line x
/// Number_sample pixels covers lines -0.5 to Number_line - 0.5 and
/// samples -0.5 to Number_sample - 0.5. True if (Line, Sample) is in
/// that area (false for a NaN).
//-----------------------------------------------------------------------

inline bool pixel_area_contains(double Line, double Sample, int Number_line,
                                int Number_sample)
{
  return Line >= -0.5 && Line < Number_line - 0.5 && Sample >= -0.5 &&
         Sample < Number_sample - 0.5;
}

//-----------------------------------------------------------------------
/// A coordinate in the area of an image (pixel_area_contains) moved to
/// the nearest place a point read or interpolation is valid, 0 to
/// Number - 1. So the outer half of an edge pixel takes the value at
/// the edge pixel's centre, the same at both edges (D2).
//-----------------------------------------------------------------------

inline double clamp_to_centres(double X, int Number)
{
  return std::clamp(X, 0.0, std::max(Number - 1.0, 0.0));
}
} // namespace GeoCal
