#pragma once
#include "raster_image_multi_band_variable.h"

namespace GeoCal {
/****************************************************************/ /**
  Some classes most naturally generate a RasterImageMultiBand by
  calculating a results for an array of data (e.g., a tile). This
  class handles the common behavior for these classes.

  This is very similar to RasterImageMultiBand made upf of CalcRaster,
  the difference is that for this class it makes sense to calculate
  all the bands at once.

  Thread safety: not safe to read from several threads at once, even
  through the const functions: reading fills the cached data (data,
  lstart, sstart) without a lock. Use one object per thread, or read
  the data in one thread.
*******************************************************************/
class CalcRasterMultiBand : public RasterImageMultiBandVariable {
public:
  blitz::Array<double, 3> read_double(int Lstart, int Sstart, int Nline,
                                      int Nsamp) const override;

  //-----------------------------------------------------------------------
  /// We generally need doubles for copying CalcRaster. Specific classes
  /// can override this if desired, but the default should be to use
  /// doubles.
  //-----------------------------------------------------------------------

  bool copy_needs_double() const override { return true; }

  //-----------------------------------------------------------------------
  /// The array that calc fills in. Public so python ("data") can use it
  /// on any CalcRasterMultiBand, see CalcRaster::data_ptr.
  //-----------------------------------------------------------------------

  blitz::Array<double, 3>& data_ptr() { return data; }
protected:
  mutable blitz::Array<double, 3> data;

  //-----------------------------------------------------------------------
  /// Calculate data for given array. Data will be written in data
  /// member variable, which has already been resize to the correct
  /// dimension.
  //-----------------------------------------------------------------------

  virtual void calc(int Lstart, int Sstart) const = 0;

  //-----------------------------------------------------------------------
  /// Default constructor, derived classes should fill in protected
  /// variables.
  //-----------------------------------------------------------------------

  CalcRasterMultiBand() = default;

  //-----------------------------------------------------------------------
  /// Constructor that we find the size information from the given
  /// sample image. We set the tile size to the given tile size, or to
  /// the tile size Img and copy the map and RPC information.
  ///
  /// Note that this is *not* a copy constructor, we don't copy the
  /// underlying data.
  //-----------------------------------------------------------------------

  CalcRasterMultiBand(const RasterImage& Img, int Nband,
                      int Number_tile_line = -1, int Number_tile_sample = -1,
                      int Number_tile = 4)
  {
    initialize(Img, Nband, Number_tile_line, Number_tile_sample, Number_tile);
  }

  CalcRasterMultiBand(int Nline, int Nsamp, int Nband,
                      int Number_tile_line = -1, int Number_tile_sample = -1,
                      int Number_tile = 4)
  {
    initialize(Nline, Nsamp, Nband, Number_tile_line, Number_tile_sample,
               Number_tile);
  }

  CalcRasterMultiBand(const MapInfo& Mi, int Nband, int Number_tile_line = -1,
                      int Number_tile_sample = -1, int Number_tile = 4)
  {
    initialize(Mi, Nband, Number_tile_line, Number_tile_sample, Number_tile);
  }

  void initialize(const RasterImage& Img, int Nband, int Number_tile_line = -1,
                  int Number_tile_sample = -1, int Number_tile = 4);
  void initialize(int Nline, int Nsamp, int Nband, int Number_tile_line = -1,
                  int Number_tile_sample = -1, int Number_tile = 4);
  void initialize(const MapInfo&, int Nband, int Number_tile_line = -1,
                  int Number_tile_sample = -1, int Number_tile = 4);
private:
  mutable int lstart{};
  mutable int sstart{};
  GEOCAL_SERIALIZABLE_SPLIT();
};
}
GEOCAL_EXPORT_KEY(CalcRasterMultiBand);
