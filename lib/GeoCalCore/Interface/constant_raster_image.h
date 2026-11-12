#ifndef CONSTANT_RASTER_IMAGE_H
#define CONSTANT_RASTER_IMAGE_H
#include "raster_image_variable.h"

namespace GeoCal {
/****************************************************************/ /**
  This is a simple implementation of a RasterImage, where the data is 
  just a constant fixed value.
*******************************************************************/

class ConstantRasterImage : public RasterImageVariable {
public:
  //-----------------------------------------------------------------------
  /// Construct a ConstantRasterImage of the given size.
  //-----------------------------------------------------------------------

  ConstantRasterImage(int Number_line, int Number_sample, int Value)
    : RasterImageVariable(Number_line, Number_sample), data_(Value)
  {
  }

  //-----------------------------------------------------------------------
  /// Construct a MemoryRasterImage of the given MapInfo.
  //-----------------------------------------------------------------------

  ConstantRasterImage(const MapInfo& Mi, int Value)
    : RasterImageVariable(Mi), data_(Value)
  {
  }

  ~ConstantRasterImage() override = default;

  int unchecked_read(int UNUSED(Line), int UNUSED(Sample)) const override
  {
    return data_;
  }
  double unchecked_read_double(int UNUSED(Line),
                               int UNUSED(Sample)) const override
  {
    return static_cast<double>(data_);
  }
  void read_ptr(int Lstart, int Sstart, int Number_line, int Number_sample,
                int* Res) const override
  {
    range_check(Lstart, 0, number_line() - (Number_line - 1));
    range_check(Sstart, 0, number_sample() - (Number_sample - 1));
    for(int i = Lstart; i < Lstart + Number_line; ++i)
      for(int j = Sstart; j < Sstart + Number_sample; ++j, ++Res)
        *Res = data_;
  }
  void unchecked_write(int UNUSED(Line), int UNUSED(Sample),
                       int UNUSED(Val)) override
  {
    throw Exception("Not implemented");
  }
  void unchecked_write(int UNUSED(Line), int UNUSED(Sample),
                       double UNUSED(Val)) override
  {
    throw Exception("Not implemented");
  }
  void print(std::ostream& Os) const override
  {
    Os << "RasterImage of " << number_line() << " x " << number_sample()
       << " constant value of " << data_ << "\n";
  }
protected:
  ConstantRasterImage() = default;
private:
  int data_{}; /// <Underlying data.
  GEOCAL_SERIALIZABLE();
};

}

GEOCAL_EXPORT_KEY(ConstantRasterImage);
#endif
