#pragma once
#include "raster_image_variable.h"
#include "shared_tile_cache.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

namespace GeoCal {
/****************************************************************/ /**
  Some classes most naturally generate a RasterImage by calculating
  a results for an array of data (e.g., a tile). This class handles
  the common behavior for these classes.

  A derived class supplies calc, which fills the array it is given.
  Pixels are read through tiles of number_tile_line() x
  number_tile_sample(), number_tile() of them. In a class marked thread
  safe (decided at the first read, from thread_safety()) the tiles are
  shared by the threads (SharedTileCache): each tile is calculated
  once, while other threads go on with other tiles. Otherwise each
  object keeps its own tiles, as before, and must be read from one
  thread at a time; that includes every python subclass, whose calc
  can't hold a tile other python threads wait for (the GIL).

  The choice is made once. An object that chose its own tiles stays
  not thread safe afterwards (thread_safety_members lists a marker
  that isn't), even if what it holds changes so it would otherwise
  walk as thread safe: its own tiles have no lock. So a derived class
  that lists members calls CalcRaster::thread_safety_members first.

  Pixel reads (read, read_double of one pixel, interpolate) go through
  the kept tiles; area reads (read_double of an area, copy) calculate
  again. So a tile calculated before an input changed is stale. The
  classes based on an ImageGroundConnection (IgcMapProjected,
  IgcSimulated, IgcSimulatedRayCaster, IgcMapProjectedMultiBand) observe
  it and drop their tiles when it changes (its setters, its parameters,
  the orbit, camera or connection it wraps; see ImageGroundConnection).
  A change of an input that isn't observed is not seen until
  clear_cache() is called: an image written to (RasterAveraged's image,
  say), a DEM or image file changed on disk, an object changed in place
  that doesn't notify, or anything a python subclass's calc uses.

  Thread safety: as marked by the derived class. calc is called from
  several threads at once (for different areas) in a class marked
  thread safe. clear_cache (and so a change of an observed input) needs
  exclusive use: no read in another thread, and no reader() kept from
  before.
*******************************************************************/

//-----------------------------------------------------------------------
/// What a CalcRaster that keeps its own tiles lists in
/// thread_safety_members: not thread safe, so the object isn't either.
//-----------------------------------------------------------------------

class CalcRasterOwnTiles final : public GenericObject {};

class CalcRaster : public RasterImageVariable {
public:
  int unchecked_read(int Line, int Sample) const override
  {
    return static_cast<int>(unchecked_read_double(Line, Sample));
  }
  double unchecked_read_double(int Line, int Sample) const override
  {
    // The serial case (own tiles) inline, as before.
    if(mode_.load(std::memory_order_acquire) == OWN)
      return swap(Line, Sample)(Line, Sample);
    return read_shared_or_decide(Line, Sample);
  }
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    RasterImageVariable::thread_safety_members(Res);
    if(mode_.load(std::memory_order_acquire) == OWN)
      Res.push_back(&own_tiles_marker);
  }
  std::unique_ptr<RasterImage::Reader> reader() const override;
  void read_into(int Lstart, int Sstart, const RasterView& Res) const override;
  bool copy_needs_double() const override { return true; }
  blitz::Array<double, 2> read_double(int Lstart, int Sstart, int Number_line,
                                      int Number_sample) const override;
  void unchecked_write(int Line, int Sample, int Val) override;
  void unchecked_write(int Line, int Sample, double Val) override;

  //-----------------------------------------------------------------------
  /// The array a python subclass's calc fills (its data attribute),
  /// during the call. Not used by C++ subclasses, which get the array
  /// as calc's argument.
  //-----------------------------------------------------------------------

  blitz::Array<double, 2>& data_ptr() { return python_data_; }

  //-----------------------------------------------------------------------
  /// Number of tiles kept (per thread, in a class marked thread safe).
  //-----------------------------------------------------------------------

  int number_tile() const { return number_tile_; }

  void clear_cache() const;
protected:
  //-----------------------------------------------------------------------
  /// Calculate the data for the area starting at Lstart, Sstart, into
  /// Res, which has the area's size (Res.rows() lines, Res.cols()
  /// samples), indexed from 0. Called from several threads at once in a
  /// class marked thread safe.
  ///
  /// (Before GeoCal 2.0 this was calc(Lstart, Sstart), filling the
  /// protected member data.)
  //-----------------------------------------------------------------------

  virtual void calc(int Lstart, int Sstart,
                    blitz::Array<double, 2>& Res) const = 0;

  //-----------------------------------------------------------------------
  /// Default constructor, derived classes should fill in protected
  /// variables.
  //-----------------------------------------------------------------------

  explicit CalcRaster(int Number_tile = 4) : number_tile_(Number_tile) {}

  //-----------------------------------------------------------------------
  /// Constructor that we give a size to. The tile size is set to the
  /// full size of the image, and map_info_ is set to null.
  //-----------------------------------------------------------------------

  CalcRaster(int Nline, int Nsamp, int Number_tile = 4)
    : RasterImageVariable(Nline, Nsamp), number_tile_(Number_tile)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor that we give a size and tile size to.
  /// map_info_ is set to null.
  //-----------------------------------------------------------------------

  CalcRaster(int Nline, int Nsamp, int Ntileln, int Ntilesmp,
             int Number_tile = 4)
    : RasterImageVariable(Nline, Nsamp, Ntileln, Ntilesmp),
      number_tile_(Number_tile)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor that takes the given MapInfo. The tile size is set to
  /// the full size of the image.
  //-----------------------------------------------------------------------

  explicit CalcRaster(const MapInfo& Mi, int Number_tile = 4)
    : RasterImageVariable(Mi), number_tile_(Number_tile)
  {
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
    : RasterImageVariable(Img), number_tile_(Number_tile)
  {
    number_tile_line_ = Img.number_tile_line();
    number_tile_sample_ = Img.number_tile_sample();
  }

  //-----------------------------------------------------------------------
  /// For a python subclass's calc (see data_ptr).
  //-----------------------------------------------------------------------

  mutable blitz::Array<double, 2> python_data_;
private:
  int number_tile_ = 4;
  // Decided at the first read (the derived class sets the size and
  // tile size in its constructor): shared tiles for a class marked
  // thread safe, else this object's own.
  enum Mode { UNDECIDED, OWN, SHARED };
  mutable std::atomic<int> mode_{UNDECIDED};
  mutable std::once_flag decide_;
  mutable std::unique_ptr<SharedTileCache<double, 2>> shared_;
  mutable std::vector<blitz::Array<double, 2>> tile;
  mutable std::size_t next_swap = 0;
  void decide() const;
  double read_shared_or_decide(int Line, int Sample) const;
  class SharedReader;
  static inline const CalcRasterOwnTiles own_tiles_marker{};
  const blitz::Array<double, 2>& swap(int Line, int Sample) const;
  void calc_area(int Lstart, int Sstart, double* Res, int Number_line,
                 int Number_sample) const;
  GEOCAL_SERIALIZABLE_SPLIT();
};
}

GEOCAL_EXPORT_KEY(CalcRaster);
