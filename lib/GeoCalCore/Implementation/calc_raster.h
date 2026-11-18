#pragma once
#include "raster_image_variable.h"

namespace GeoCal {
/****************************************************************/ /**
  Some classes most naturally generate a RasterImage by calculating 
  a results for an array of data (e.g., a tile). This class handles
  the common behavior for these classes.

  Thread safety: not safe to read from several threads at once, even
  through the const functions: reading fills the cached tiles (tile,
  next_swap, lstart, sstart) without a lock. Use one object per thread,
  or read the data in one thread.
*******************************************************************/
class CalcRaster : public RasterImageVariable {
public:
  int unchecked_read(int Line, int Sample) const override
  {
    return static_cast<int>(unchecked_read_double(Line, Sample));
  }
  double unchecked_read_double(int Line, int Sample) const override
  {
    return swap(Line, Sample)(Line, Sample);
  }
  void read_ptr(int Lstart, int Sstart, int Number_line, int Number_sample,
                int* Res) const override;

  //-----------------------------------------------------------------------
  /// We generally need doubles for copying CalcRaster. Specific classes
  /// can override this if desired, but the default should be to use
  /// doubles.
  //-----------------------------------------------------------------------

  bool copy_needs_double() const override { return true; }

  //-----------------------------------------------------------------------
  /// Calculate the results as a blitz::Array of doubles.
  //-----------------------------------------------------------------------

  blitz::Array<double, 2> read_double(int Lstart, int Sstart, int Number_line,
                                      int Number_sample) const override;
  void unchecked_write(int Line, int Sample, int Val) override;
  void unchecked_write(int Line, int Sample, double Val) override;
  //-----------------------------------------------------------------------
  /// The array that calc fills in. This is public so python (which
  /// calls it "data") can use it on any CalcRaster: it was protected,
  /// so SWIG only allowed it on a python derived class, and called it
  /// through a null pointer for a C++ class (e.g., ScaleImage).
  //-----------------------------------------------------------------------

  blitz::Array<double, 2>& data_ptr() { return data; }

  //-----------------------------------------------------------------------
  /// Number of tiles kept (the Number_tile constructor argument).
  //-----------------------------------------------------------------------

  int number_tile() const { return static_cast<int>(tile.size()); }
protected:
  mutable blitz::Array<double, 2> data;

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

  explicit CalcRaster(int Number_tile = 4)
    : tile(static_cast<std::size_t>(Number_tile)), lstart(-1), sstart(-1)
  {
    next_swap = tile.begin();
  }

  //-----------------------------------------------------------------------
  /// Constructor that we give a size to. The tile size is set to the
  /// full size of the image, and map_info_ is set to null.
  //-----------------------------------------------------------------------

  CalcRaster(int Nline, int Nsamp, int Number_tile = 4)
    : RasterImageVariable(Nline, Nsamp), data(0, 0),
      tile(static_cast<std::size_t>(Number_tile)), lstart(-1), sstart(-1)
  {
    next_swap = tile.begin();
  }

  //-----------------------------------------------------------------------
  /// Constructor that we give a size and tile size to.
  /// map_info_ is set to null.
  //-----------------------------------------------------------------------

  CalcRaster(int Nline, int Nsamp, int Ntileln, int Ntilesmp,
             int Number_tile = 4)
    : RasterImageVariable(Nline, Nsamp, Ntileln, Ntilesmp), data(0, 0),
      tile(static_cast<std::size_t>(Number_tile)), lstart(-1), sstart(-1)
  {
    next_swap = tile.begin();
  }

  //-----------------------------------------------------------------------
  /// Constructor that takes the given MapInfo. The tile size is set to
  /// the full size of the image.
  //-----------------------------------------------------------------------

  explicit CalcRaster(const MapInfo& Mi, int Number_tile = 4)
    : RasterImageVariable(Mi), data(0, 0),
      tile(static_cast<std::size_t>(Number_tile)), lstart(-1), sstart(-1)
  {
    next_swap = tile.begin();
  }

  //-----------------------------------------------------------------------
  /// Constructor that we find the size information from the given
  /// sample image. We set the tile size to the same as Img,
  /// and copy the map and RPC information.
  ///
  /// Note that this is *not* a copy constructor, we don't copy the
  /// underlying data.
  //-----------------------------------------------------------------------
  explicit CalcRaster(const RasterImage& Img, int Number_tile = 4)
    : RasterImageVariable(Img), data(0, 0),
      tile(static_cast<std::size_t>(Number_tile)), lstart(-1), sstart(-1)
  {
    number_tile_line_ = Img.number_tile_line();
    number_tile_sample_ = Img.number_tile_sample();
    next_swap = tile.begin();
  }
private:
  mutable std::vector<blitz::Array<double, 2>> tile;
  mutable std::vector<blitz::Array<double, 2>>::iterator next_swap;
  const blitz::Array<double, 2>& swap(int Line, int Sample) const;

  mutable int lstart;
  mutable int sstart;
  GEOCAL_SERIALIZABLE_SPLIT();
};
}
GEOCAL_EXPORT_KEY(CalcRaster);
