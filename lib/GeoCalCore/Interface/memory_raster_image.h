#pragma once
#include "raster_image_variable.h"
#include <blitz/array.h>
#include <algorithm>
#include <type_traits>
#include <vector>

namespace GeoCal {
/****************************************************************/ /**
  This is a simple implementation of a RasterImage, where the data is 
  just stored in a 2D array. 

  This is useful both for testing and to read all of another
  RasterImage into memory.

  Note that this stores data as int type, so floating point data gets
  truncated to int. memory_raster_image_copy copies an image that
  holds real values into a MemoryRasterImageFloat instead.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class MemoryRasterImage : public RasterImageVariable {
public:
  GEOCAL_THREAD_SAFE(MemoryRasterImage)
  //-----------------------------------------------------------------------
  /// Construct a MemoryRasterImage of the given size, filled with 0.
  //-----------------------------------------------------------------------

  explicit MemoryRasterImage(int Number_line = 0, int Number_sample = 0)
    : RasterImageVariable(Number_line, Number_sample),
      data_(std::max(Number_line, 0), std::max(Number_sample, 0))
  {
    check_read_size(Number_line, Number_sample);
    data_ = 0;
  }

  //-----------------------------------------------------------------------
  /// Construct a MemoryRasterImage of the given size, and fill with
  /// given value (useful in particular for unit tests that just need
  /// "an image" without caring about the content)
  //-----------------------------------------------------------------------

  MemoryRasterImage(int Number_line, int Number_sample, int Fill_value)
    : RasterImageVariable(Number_line, Number_sample),
      data_(std::max(Number_line, 0), std::max(Number_sample, 0))
  {
    check_read_size(Number_line, Number_sample);
    data_ = Fill_value;
  }

  explicit MemoryRasterImage(const RasterImage& Img,
                             int Number_line_to_read = -1,
                             int Number_sample_to_read = -1);

  //-----------------------------------------------------------------------
  /// Construct a MemoryRasterImage of the given MapInfo, filled with 0.
  //-----------------------------------------------------------------------

  explicit MemoryRasterImage(const MapInfo& Mi)
    : RasterImageVariable(Mi), data_(number_line(), number_sample())
  {
    data_ = 0;
  }

  //-----------------------------------------------------------------------
  /// Underlying data.
  //-----------------------------------------------------------------------

  blitz::Array<int, 2>& data() { return data_; }

  //-----------------------------------------------------------------------
  /// Underlying data.
  //-----------------------------------------------------------------------

  const blitz::Array<int, 2>& data() const { return data_; }

  int unchecked_read(int Line, int Sample) const override
  {
    return data_(Line, Sample);
  }
  double unchecked_read_double(int Line, int Sample) const override
  {
    return static_cast<double>(data_(Line, Sample));
  }
  void read_into(int Lstart, int Sstart, const RasterView& Res) const override
  {
    auto Number_line = static_cast<int>(Res.extent(0));
    auto Number_sample = static_cast<int>(Res.extent(1));
    range_check(Lstart, 0, number_line() - (Number_line - 1));
    range_check(Sstart, 0, number_sample() - (Number_sample - 1));
    if(Number_line == 0 || Number_sample == 0)
      return;
    raster_view_blitz(Res) =
        data_(blitz::Range(Lstart, Lstart + Number_line - 1),
              blitz::Range(Sstart, Sstart + Number_sample - 1));
  }
  void unchecked_write(int Line, int Sample, int Val) override
  {
    data_(Line, Sample) = Val;
  }
  void unchecked_write(int Line, int Sample, double Val) override
  {
    data_(Line, Sample) = static_cast<int>(Val);
  }
  void print(std::ostream& Os) const override;
private:
  blitz::Array<int, 2> data_; ///< Underlying data.
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a variation of MemoryRasterImage where the data comes from
  outside of this class.
*******************************************************************/

template<class T> class MemoryRasterImageRef : public RasterImageVariable {
public:
  //-----------------------------------------------------------------------
  /// Construct a MemoryRasterImageRes of the given size, pointing to
  /// the given data. Note that the lifetime of the data is managed
  /// outside of this class.
  //-----------------------------------------------------------------------

  MemoryRasterImageRef(T* d, int Number_line, int Number_sample)
    : RasterImageVariable(Number_line, Number_sample),
      data_(d, blitz::shape(Number_line, Number_sample), blitz::neverDeleteData)
  {
  }

  //-----------------------------------------------------------------------
  /// Variation of constructor that shares the data of a blitz array
  /// (a reference, counted by blitz, so the data lives as long as this
  /// object does, whatever happens to the array it came from).
  //-----------------------------------------------------------------------

  explicit MemoryRasterImageRef(const blitz::Array<T, 2>& Data)
    : RasterImageVariable(Data.rows(), Data.cols()), data_(Data)
  {
  }

  //-----------------------------------------------------------------------
  /// Variation of constructor that takes ownership of an underlying
  /// vector with the data. This can give a simpler interface in
  /// instances where we don't want to maintain ownership outside of
  /// this class.
  //-----------------------------------------------------------------------

  MemoryRasterImageRef(const std::shared_ptr<std::vector<T>>& Raw_data,
                       std::vector<T>::size_type Offset, int Number_line,
                       int Number_sample)
    : RasterImageVariable(Number_line, Number_sample),
      data_(&(*Raw_data)[Offset], blitz::shape(Number_line, Number_sample),
            blitz::neverDeleteData),
      raw_data_(Raw_data)
  {
  }

  //-----------------------------------------------------------------------
  /// Underlying data.
  //-----------------------------------------------------------------------

  blitz::Array<T, 2>& data() { return data_; }

  //-----------------------------------------------------------------------
  /// Underlying data.
  //-----------------------------------------------------------------------

  const blitz::Array<T, 2>& data() const { return data_; }

  //-----------------------------------------------------------------------
  /// Return pixel value at given line and sample.
  //-----------------------------------------------------------------------

  int unchecked_read(int Line, int Sample) const override
  {
    return static_cast<int>(data_(Line, Sample));
  }

  double unchecked_read_double(int Line, int Sample) const override
  {
    return static_cast<double>(data_(Line, Sample));
  }

  //-----------------------------------------------------------------------
  /// The values are real for a float or double T (Phase 11 decision
  /// D6; the bands of GdalRasterImage::read_all_bands, say).
  //-----------------------------------------------------------------------

  bool copy_needs_double() const override
  {
    return std::is_floating_point_v<T>;
  }

  //-----------------------------------------------------------------------
  /// Return a subset of the image.
  //-----------------------------------------------------------------------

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

  //-----------------------------------------------------------------------
  /// Write the pixel value to the given location.
  //-----------------------------------------------------------------------

  void unchecked_write(int Line, int Sample, int Val) override
  {
    data_(Line, Sample) = static_cast<T>(Val);
  }
  void unchecked_write(int Line, int Sample, double Val) override
  {
    data_(Line, Sample) = static_cast<T>(Val);
  }

  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override
  {
    Os << "MemoryRasterImageRef of " << number_line() << " x "
       << number_sample() << " all in memory\n";
  }
private:
  blitz::Array<T, 2> data_; ///< Underlying data.
  std::shared_ptr<std::vector<T>> raw_data_;
};

}

GEOCAL_EXPORT_KEY(MemoryRasterImage);
