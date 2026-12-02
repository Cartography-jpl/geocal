#pragma once
#include "raster_image_variable.h"
#include <blitz/array.h>
#include <memory>
#include <vector>

namespace GeoCal {
/****************************************************************/ /**
  Variation of MemoryRasterImage that stores real values (as double,
  so twice the memory of MemoryRasterImage's int).
*******************************************************************/

class MemoryRasterImageFloat : public RasterImageVariable {
public:
  //-----------------------------------------------------------------------
  /// Construct a MemoryRasterImage of the given size.
  //-----------------------------------------------------------------------

  explicit MemoryRasterImageFloat(int Number_line = 0, int Number_sample = 0)
    : RasterImageVariable(Number_line, Number_sample),
      data_(std::max(Number_line, 0), std::max(Number_sample, 0))
  {
    check_read_size(Number_line, Number_sample);
    // 0, as MemoryRasterImage (this was uninitialized)
    data_ = 0;
  }

  MemoryRasterImageFloat(int Number_line, int Number_sample, double Fill_value)
    : RasterImageVariable(Number_line, Number_sample),
      data_(std::max(Number_line, 0), std::max(Number_sample, 0))
  {
    check_read_size(Number_line, Number_sample);
    data_ = Fill_value;
  }

  explicit MemoryRasterImageFloat(const MapInfo& Mi)
    : RasterImageVariable(Mi), data_(number_line(), number_sample())
  {
  }

  explicit MemoryRasterImageFloat(const RasterImage& Img,
                                  int Number_line_to_read = -1,
                                  int Number_sample_to_read = -1);

  //-----------------------------------------------------------------------
  /// The values are real (Phase 11 decision D6).
  //-----------------------------------------------------------------------

  bool copy_needs_double() const override { return true; }

  //-----------------------------------------------------------------------
  /// Underlying data.
  //-----------------------------------------------------------------------

  blitz::Array<double, 2>& data() { return data_; }

  //-----------------------------------------------------------------------
  /// Underlying data.
  //-----------------------------------------------------------------------

  const blitz::Array<double, 2>& data() const { return data_; }

  int unchecked_read(int Line, int Sample) const override
  {
    return static_cast<int>(data_(Line, Sample));
  }
  double unchecked_read_double(int Line, int Sample) const override
  {
    return data_(Line, Sample);
  }
  void read_into(int Lstart, int Sstart, const RasterView& Res) const override
  {
    auto Number_line = static_cast<int>(Res.extent(0));
    auto Number_sample = static_cast<int>(Res.extent(1));
    range_check(Lstart, 0, number_line() - (Number_line - 1));
    range_check(Sstart, 0, number_sample() - (Number_sample - 1));
    for(int i = 0; i < Number_line; ++i)
      for(int j = 0; j < Number_sample; ++j)
        Res[i, j] = static_cast<int>(data_(Lstart + i, Sstart + j));
  }
  void unchecked_write(int Line, int Sample, int Val) override
  {
    data_(Line, Sample) = Val;
  }
  void unchecked_write(int Line, int Sample, double Val) override
  {
    data_(Line, Sample) = Val;
  }
  void write(int Lstart, int Sstart, const blitz::Array<int, 2>& A) override;
  void write(int Lstart, int Sstart, const blitz::Array<double, 2>& A) override;
  void print(std::ostream& Os) const override;
  blitz::Array<double, 2> read_double(int Lstart, int Sstart, int Nline,
                                      int Nsamp) const override;
private:
  blitz::Array<double, 2> data_; ///< Underlying data.
  GEOCAL_SERIALIZABLE();
};

std::shared_ptr<RasterImage>
memory_raster_image_copy(const RasterImage& Img, int Number_line_to_read = -1,
                         int Number_sample_to_read = -1);
}

GEOCAL_EXPORT_KEY(MemoryRasterImageFloat);
