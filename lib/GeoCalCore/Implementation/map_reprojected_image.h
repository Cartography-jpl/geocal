#pragma once
#include "raster_image_variable.h"

namespace GeoCal {
/****************************************************************/ /**
  This is a RasterImage that has been resampled to a different
  map projection and/or a different resolution.

  To do this we do two steps:

  1. We calculate roughly what the difference in resolution is between
     the original and final MapInfo. We do this at the center pixel of
     the original data: a step of one final pixel in line and in
     sample, taken back into the original data, gives how many
     original lines and samples one final pixel spans (the length of
     each row of that jacobian, so a final map rotated against the
     original gets the same averaging as an unrotated one of the same
     pixel size). We then use RasterAveraged to average the original data
     to roughly the resolution of the final MapInfo. If the final
     MapInfo is near the same resolution as the original, or if it has
     a higher resolution, then we don't do any averaging.

  2. We then interpolate the possibly averaged data to the final
     projection.

  It is ok if the final MapInfo contains areas outside of the original
  data. For any pixel outside of the original data, we just return a
  value of 0.

  This class calculates the reprojected data on the fly. Sometimes
  this is what you want, but if you are going to be using the
  resulting data a few times, you may want to use a
  MemoryRasterImage to generate a copy once and keep it in
  memory.
*******************************************************************/

class MapReprojectedImage : public RasterImageVariable {
public:
  MapReprojectedImage(const std::shared_ptr<RasterImage>& Img_in,
                      const MapInfo& Mi, int Line_avg = -1,
                      int Sample_avg = -1);

  int unchecked_read(int Line, int Sample) const override
  {
    return static_cast<int>(unchecked_read_double(Line, Sample));
  }
  double unchecked_read_double(int Line, int Sample) const override;

  //-----------------------------------------------------------------------
  /// Real values if the image we read is (a real image, or the
  /// RasterAveraged of an image we average): read_double and copy then
  /// keep the fractions of the interpolation (Phase 11 decision D6).
  /// For an image of integers read without averaging they are the int
  /// read, the interpolated value truncated, as in GeoCal 1.x.
  //-----------------------------------------------------------------------

  bool copy_needs_double() const override { return img->copy_needs_double(); }
  void read_into(int Lstart, int Sstart, const RasterView& Res) const override;
  void unchecked_write(int Line, int Sample, int Val) override;
  void unchecked_write(int Line, int Sample, double Val) override;

  void print(std::ostream& Os) const override;
  std::shared_ptr<RasterImage> raw_image_ptr() const { return img; }
private:
  std::shared_ptr<RasterImage> img;
  ///< Underlying data, possibly averaged
  ///using RasterAveraged.
};

}
