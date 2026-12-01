#pragma once
#include "raster_image_variable.h"

namespace GeoCal {
/****************************************************************/ /**
  This allows you to take a subset of a larger RasterImage and treat
  it like a RasterImage in its own right.
*******************************************************************/

class SubRasterImage : public RasterImageVariable {
public:
  SubRasterImage(const std::shared_ptr<RasterImage>& Raster_image,
                 int Start_line, int Start_sample, int Number_line,
                 int Number_sample);
  SubRasterImage(const std::shared_ptr<RasterImage>& Raster_image,
                 const std::vector<std::shared_ptr<GroundCoordinate>>& Pt,
                 int boundary = 0);
  SubRasterImage(const std::shared_ptr<RasterImage>& Raster_image,
                 const MapInfo& Mi, int boundary = 0);

  //-----------------------------------------------------------------------
  /// Start line of underlying data.
  //-----------------------------------------------------------------------

  int start_line() const { return start_line_; }

  //-----------------------------------------------------------------------
  /// Start sample of underlying data.
  //-----------------------------------------------------------------------

  int start_sample() const { return start_sample_; }

  //-----------------------------------------------------------------------
  /// Underlying full raster image.
  //-----------------------------------------------------------------------

  const RasterImage& full_raster_image() const { return *data_; }

  //-----------------------------------------------------------------------
  /// Underlying full raster image.
  //-----------------------------------------------------------------------

  const std::shared_ptr<RasterImage>& full_raster_image_ptr() const
  {
    return data_;
  }

  //-----------------------------------------------------------------------
  /// Underlying full raster image.
  //-----------------------------------------------------------------------

  RasterImage& full_raster_image() { return *data_; }
  bool copy_needs_double() const override { return data_->copy_needs_double(); }

  int unchecked_read(int Line, int Sample) const override
  {
    return data_->unchecked_read(Line + start_line_, Sample + start_sample_);
  }
  double unchecked_read_double(int Line, int Sample) const override
  {
    return data_->unchecked_read_double(Line + start_line_,
                                        Sample + start_sample_);
  }

  //-----------------------------------------------------------------------
  /// A Reader for the calling thread, reading through the underlying
  /// image's reader (so a tiled image finds the thread's tiles once).
  /// It interpolates from the underlying pixels itself rather than
  /// calling the underlying unchecked_interpolate at an offset
  /// position, which would round the fraction differently.
  //-----------------------------------------------------------------------

  std::unique_ptr<RasterImage::Reader> reader() const override
  {
    return std::make_unique<OffsetReader>(*this, data_->reader(), start_line_,
                                          start_sample_);
  }
  void read_into(int Lstart, int Sstart, const RasterView& Res) const override;
  blitz::Array<double, 2> read_double(int Lstart, int Sstart, int Number_line,
                                      int Number_sample) const override
  {
    // The same checks as read: the underlying image only checks its own
    // size, which is larger.
    check_read_size(Number_line, Number_sample);
    range_check(Lstart, 0, number_line() - Number_line + 1);
    range_check(Sstart, 0, number_sample() - Number_sample + 1);
    return data_->read_double(Lstart + start_line_, Sstart + start_sample_,
                              Number_line, Number_sample);
  }
  void unchecked_write(int Line, int Sample, int Val) override;
  void unchecked_write(int Line, int Sample, double Val) override;

  void print(std::ostream& Os) const override;
private:
  class OffsetReader final : public RasterImage::Reader {
  public:
    OffsetReader(const RasterImage& Img,
                 std::unique_ptr<RasterImage::Reader>&& R, int Start_line,
                 int Start_sample)
      : RasterImage::Reader(Img), r_(std::move(R)), start_line_(Start_line),
        start_sample_(Start_sample)
    {
    }
    double unchecked_read_double(int Line, int Sample) const override
    {
      return r_->unchecked_read_double(Line + start_line_,
                                       Sample + start_sample_);
    }
    double unchecked_interpolate(double Line, double Sample) const override
    {
      return bilinear_interpolate(
          [this](int I, int J) { return unchecked_read_double(I, J); }, Line,
          Sample);
    }
  private:
    std::unique_ptr<RasterImage::Reader> r_;
    int start_line_, start_sample_;
  };
  std::shared_ptr<RasterImage> data_; ///<Underlying data.
  int start_line_{};                  ///<Starting line of
                                      ///underlying data
  int start_sample_{};                ///<Starting sample of
                                      ///underlying data
  SubRasterImage() = default;
  GEOCAL_SERIALIZABLE();
};
}
GEOCAL_EXPORT_KEY(SubRasterImage);
