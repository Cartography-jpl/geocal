#pragma once
#include "raster_image_variable.h"

namespace GeoCal {
/****************************************************************/ /**
  This is a simple implementation of a RasterImage, where the data is 
  just a constant fixed value.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class ConstantRasterImage : public RasterImageVariable {
public:
  GEOCAL_THREAD_SAFE(ConstantRasterImage)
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

  int unchecked_read(int UNUSED(Line), int UNUSED(Sample)) const override
  {
    return data_;
  }
  double unchecked_read_double(int UNUSED(Line),
                               int UNUSED(Sample)) const override
  {
    return static_cast<double>(data_);
  }
  void read_into(int Lstart, int Sstart, const RasterView& Res) const override
  {
    auto Number_line = static_cast<int>(Res.extent(0));
    auto Number_sample = static_cast<int>(Res.extent(1));
    range_check(Lstart, 0, number_line() - (Number_line - 1));
    range_check(Sstart, 0, number_sample() - (Number_sample - 1));
    if(Number_line == 0 || Number_sample == 0)
      return;
    raster_view_blitz(Res) = data_;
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
