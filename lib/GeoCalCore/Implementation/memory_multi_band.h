#ifndef MEMORY_MULTI_BAND_H
#define MEMORY_MULTI_BAND_H
#include "raster_image_multi_band_variable.h"

namespace GeoCal {
/****************************************************************/ /**
  This reads a RasterImageMultiBand into memory, and allow access that
  memory. 
*******************************************************************/

class MemoryMultiBand : public RasterImageMultiBandVariable {
public:
  explicit MemoryMultiBand(const RasterImageMultiBand& R);
  ~MemoryMultiBand() override = default;

  //-----------------------------------------------------------------------
  /// This the underlying data. This is ordered by band, line, and sample.
  //-----------------------------------------------------------------------

  const blitz::Array<int, 3>& data() const { return data_; }

  void print(std::ostream& Os) const override { Os << "MemoryRasterImageBand"; }
private:
  blitz::Array<int, 3> data_;
};

}
#endif
