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

  A derived class supplies calc, which fills the array it is given
  (before GeoCal 2.0, calc(Lstart, Sstart) filled the protected member
  data). The last area calculated is kept, since each band reads the
  same area in turn.

  The bands are CalcRasters, whose pixel reads go through kept tiles
  (see CalcRaster): a change of an input that isn't observed is not seen
  until clear_cache() is called. IgcMapProjectedMultiBand observes its
  ImageGroundConnection and calls it when that changes.

  Thread safety: not safe to read from several threads at once, even
  through the const functions: reading keeps the last area (last_,
  lstart, sstart) without a lock. Use one object per thread, or read
  the data in one thread.
*******************************************************************/
class CalcRasterMultiBand : public RasterImageMultiBandVariable {
public:
  // The result shares its data with the last area kept (the bands read
  // it in turn): don't write to it; copy it first.
  blitz::Array<double, 3> read_double(int Lstart, int Sstart, int Nline,
                                      int Nsamp) const override;

  //-----------------------------------------------------------------------
  /// We generally need doubles for copying CalcRaster. Specific classes
  /// can override this if desired, but the default should be to use
  /// doubles.
  //-----------------------------------------------------------------------

  bool copy_needs_double() const override { return true; }

  //-----------------------------------------------------------------------
  /// The array a python subclass's calc fills (its data attribute),
  /// during the call. Not used by C++ subclasses, which get the array
  /// as calc's argument.
  //-----------------------------------------------------------------------

  blitz::Array<double, 3>& data_ptr() { return python_data_; }

  void clear_cache() const;
protected:
  //-----------------------------------------------------------------------
  /// Calculate the data for the area starting at Lstart, Sstart into
  /// Res, which is number_band() x lines x samples, indexed from 0.
  //-----------------------------------------------------------------------

  virtual void calc(int Lstart, int Sstart,
                    blitz::Array<double, 3>& Res) const = 0;

  //-----------------------------------------------------------------------
  /// For a python subclass's calc (see data_ptr).
  //-----------------------------------------------------------------------

  mutable blitz::Array<double, 3> python_data_;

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
  mutable int lstart{-1};
  mutable int sstart{-1};
  mutable blitz::Array<double, 3> last_; ///< The last area calculated.
  GEOCAL_SERIALIZABLE_SPLIT();
};
}
GEOCAL_EXPORT_KEY(CalcRasterMultiBand);
