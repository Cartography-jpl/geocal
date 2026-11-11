#ifndef SUB_RASTER_IMAGE_H
#define SUB_RASTER_IMAGE_H
#include "raster_image_variable.h"

namespace GeoCal {
/****************************************************************/ /**
  This allows you to take a subset of a larger RasterImage and treat
  it like a RasterImage in its own right.
*******************************************************************/

class SubRasterImage : public RasterImageVariable {
public:
  SubRasterImage(const boost::shared_ptr<RasterImage>& Raster_image,
                 int Start_line, int Start_sample, int Number_line,
                 int Number_sample);
  SubRasterImage(const boost::shared_ptr<RasterImage>& Raster_image,
                 const std::vector<boost::shared_ptr<GroundCoordinate>>& Pt,
                 int boundary = 0);
  SubRasterImage(const boost::shared_ptr<RasterImage>& Raster_image,
                 const MapInfo& Mi, int boundary = 0);
  ~SubRasterImage() override = default;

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

  const boost::shared_ptr<RasterImage>& full_raster_image_ptr() const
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
  void read_ptr(int Lstart, int Sstart, int Number_line, int Number_sample,
                int* Res) const override;
  blitz::Array<double, 2> read_double(int Lstart, int Sstart, int Number_line,
                                      int Number_sample) const override
  {
    return data_->read_double(Lstart + start_line_, Sstart + start_sample_,
                              Number_line, Number_sample);
  }
  void unchecked_write(int Line, int Sample, int Val) override;
  void unchecked_write(int Line, int Sample, double Val) override;

  void print(std::ostream& Os) const override;
private:
  boost::shared_ptr<RasterImage> data_; ///<Underlying data.
  int start_line_;                      ///<Starting line of
                                        ///underlying data
  int start_sample_;                    ///<Starting sample of
                                        ///underlying data
  SubRasterImage() = default;
  GEOCAL_SERIALIZABLE();
};
}
GEOCAL_EXPORT_KEY(SubRasterImage);
#endif
