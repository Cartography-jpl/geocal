#pragma once
#include "raster_image_multi_band_variable.h"

namespace GeoCal {
/****************************************************************/ /**
  This reads a RasterImageMultiBand into memory, and allow access that
  memory.

  The storage follows the source, as MemoryRasterImageFloat and
  memory_raster_image_copy do for one band: a source of integers is
  kept as int, a source that holds real values (copy_needs_double of
  it or of any band) as double, twice the memory.
*******************************************************************/

class MemoryMultiBand : public RasterImageMultiBandVariable {
public:
  explicit MemoryMultiBand(const RasterImageMultiBand& R);

  //-----------------------------------------------------------------------
  /// True if the data are kept as double (the source holds real
  /// values), false if as int.
  //-----------------------------------------------------------------------

  bool is_real() const { return is_real_; }
  bool copy_needs_double() const override { return is_real_; }

  //-----------------------------------------------------------------------
  /// This the underlying data, for an integer source. This is ordered
  /// by band, line, and sample. For a real source (is_real()) this
  /// throws: use data_double.
  //-----------------------------------------------------------------------

  const blitz::Array<int, 3>& data() const
  {
    if(is_real_)
      throw Exception("MemoryMultiBand holds real values: use data_double");
    return data_;
  }

  //-----------------------------------------------------------------------
  /// The underlying data as double, ordered by band, line, and
  /// sample. For a real source this is the data itself, for an
  /// integer source a copy.
  //-----------------------------------------------------------------------

  blitz::Array<double, 3> data_double() const
  {
    if(is_real_)
      return data_double_;
    blitz::Array<double, 3> res(data_.shape());
    res = blitz::cast<double>(data_);
    return res;
  }

  void print(std::ostream& Os) const override { Os << "MemoryRasterImageBand"; }
protected:
  MemoryMultiBand() = default;
private:
  bool is_real_{false};
  blitz::Array<int, 3> data_;
  blitz::Array<double, 3> data_double_;
  void init_band();
  GEOCAL_SERIALIZABLE_SPLIT();
};

}

GEOCAL_EXPORT_KEY(MemoryMultiBand);
GEOCAL_CLASS_VERSION(MemoryMultiBand, 1);
