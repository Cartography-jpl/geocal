#pragma once
#include "tile.h"
#include "blitz_c_order.h"
#include "map_info.h"
#include "geocal_exception.h"
#include "generic_object.h"
#include "shared_tile_cache.h"
#include "bilinear_interpolate.h"
#include <atomic>
#include <memory>
#include <optional>
#include <type_traits>
#include <iostream>
#include <utility>

namespace GeoCal {
//-----------------------------------------------------------------------
/// Throw the exception for a write to a file whose tiles are shared
/// (read only). Out of line, so the write path stays small.
//-----------------------------------------------------------------------

[[noreturn]] void tiled_file_throw_shared_write();

/****************************************************************/ /**
  This is a helper class for TiledFile. This allows access to a
  value, which can optionally be updated. If it is updated, we make
  sure that we correctly mark the affected tile as changed.
*******************************************************************/

template<class T> class TiledFileReference {
public:
  TiledFileReference(T& Val, bool& Changed) : v(&Val), c(&Changed) {}

  //-----------------------------------------------------------------------
  /// A reference that can only be read (a value in a tile shared between
  /// threads): assigning to it throws.
  //-----------------------------------------------------------------------

  explicit TiledFileReference(const T& Val)
    // Never written through: w() throws first.
    : v(const_cast<T*>(&Val)), c(nullptr)
  {
  }
  // NOLINTNEXTLINE(google-explicit-constructor): proxy for a tile value
  operator T() const { return *v; }
  TiledFileReference& operator%=(const T& Val)
  {
    w() %= Val;
    return *this;
  }
  TiledFileReference& operator&=(const T& Val)
  {
    w() &= Val;
    return *this;
  }
  TiledFileReference& operator*=(const T& Val)
  {
    w() *= Val;
    return *this;
  }
  T operator++(int) { return w()++; }
  TiledFileReference& operator++()
  {
    ++w();
    return *this;
  }
  TiledFileReference& operator+=(const T& Val)
  {
    w() += Val;
    return *this;
  }
  T operator--(int) { return w()--; }
  TiledFileReference& operator--()
  {
    --w();
    return *this;
  }
  TiledFileReference& operator-=(const T& Val)
  {
    w() -= Val;
    return *this;
  }
  TiledFileReference& operator/=(const T& Val)
  {
    w() /= Val;
    return *this;
  }
  TiledFileReference& operator=(const T& Val)
  {
    w() = Val;
    return *this;
  }
  TiledFileReference operator^=(const T& Val)
  {
    w() ^= Val;
    return *this;
  }
  TiledFileReference& operator|=(const T& Val)
  {
    w() |= Val;
    return *this;
  }
private:
  T* v;
  bool* c; ///< Null for a reference that can only be read.

  //-----------------------------------------------------------------------
  /// The value, to be written: marks its tile changed, or throws for a
  /// reference that can only be read.
  //-----------------------------------------------------------------------

  T& w()
  {
    if(!c)
      tiled_file_throw_shared_write();
    *c = true;
    return *v;
  }
};

/****************************************************************/ /**
  This class is the base class of TiledFile<T, D>. It turns out to
  be useful to factor out the part of TiledFile that doesn't depend
  on the type T. For most purposes though, you can ignore this class
  and use TiledFile<T, D> directly.

  For use with some classes, it is useful to be able to change a
  generic type T to some common type. For instance, RasterImage
  converts the types to and from int, and Dem converts to double. We 
  supply conversion routines in this base class for a few common
  types, as get_int, put_double, read_int etc.
*******************************************************************/

template<std::size_t D> class TiledFileBase : public virtual GenericObject {
public:
  //-----------------------------------------------------------------------
  /// Data type for index (e.g., int).
  //-----------------------------------------------------------------------

  using index = std::ptrdiff_t;

  //-----------------------------------------------------------------------
  /// Number of times we have swapped a tile since reset_number_swap called.
  //-----------------------------------------------------------------------

  unsigned int number_swap() const
  {
    return number_swap_.load(std::memory_order_relaxed);
  }

  //-----------------------------------------------------------------------
  /// Reset number of swap counter to 0.
  //-----------------------------------------------------------------------

  void reset_number_swap() { number_swap_.store(0, std::memory_order_relaxed); }

  //-----------------------------------------------------------------------
  /// Flush data to disk.
  //-----------------------------------------------------------------------

  virtual void flush() const = 0;

  //-----------------------------------------------------------------------
  /// File size.
  //-----------------------------------------------------------------------

  const std::array<index, D>& size() const { return size_; }

  //-----------------------------------------------------------------------
  /// Number of tiles
  //-----------------------------------------------------------------------

  unsigned int number_tile() const { return number_tile_; }

  //-----------------------------------------------------------------------
  /// Tile size.
  //-----------------------------------------------------------------------

  const std::array<index, D>& tile_size() const { return tile_size_; }

  //-----------------------------------------------------------------------
  /// Get data an convert to integer.
  //-----------------------------------------------------------------------

  virtual int get_int(const std::array<index, D>& Index) const = 0;

  //-----------------------------------------------------------------------
  /// Get data an convert to double.
  //-----------------------------------------------------------------------

  virtual double get_double(const std::array<index, D>& Index) const = 0;

  //-----------------------------------------------------------------------
  /// True if the values are real (a float or double file), not only
  /// integers (RasterImage::copy_needs_double).
  //-----------------------------------------------------------------------

  virtual bool holds_real_values() const { return false; }

  /****************************************************************/ /**
    Reads for one thread, for a run of reads (a row or tile of an
    algorithm's output). For a file with shared tiles it finds the
    thread's tiles once instead of on every read. The default just
    calls get_double.

    Use a Reader only in the thread that made it, only while the file
    exists, and not across a write, flush or anything else that drops
    the file's tiles (clear_tile): with shared tiles that is undefined
    behaviour, the thread's tiles are freed.
  *******************************************************************/

  class Reader {
  public:
    explicit Reader(const TiledFileBase<D>& F) : f_(F) {}
    virtual ~Reader() = default;
    Reader(const Reader&) = delete;
    Reader& operator=(const Reader&) = delete;

    //-----------------------------------------------------------------------
    /// As TiledFileBase::get_double.
    //-----------------------------------------------------------------------

    virtual double get_double(const std::array<index, D>& Index) const
    {
      return f_.get_double(Index);
    }

    //-----------------------------------------------------------------------
    /// Bilinear interpolation (bilinear_interpolate) at I1, I2, for a 2
    /// dimensional file. No range check.
    //-----------------------------------------------------------------------

    virtual double interpolate([[maybe_unused]] double I1,
                               [[maybe_unused]] double I2) const
    {
      if constexpr(D == 2)
        return bilinear_interpolate(
            [this](int I, int J) {
              return get_double(std::array<index, D>{{I, J}});
            },
            I1, I2);
      else
        throw Exception("interpolate is only for a 2 dimensional file");
    }
  private:
    const TiledFileBase<D>& f_;
  };

  //-----------------------------------------------------------------------
  /// A Reader for the calling thread.
  //-----------------------------------------------------------------------

  virtual std::unique_ptr<Reader> reader() const
  {
    return std::make_unique<Reader>(*this);
  }

  //-----------------------------------------------------------------------
  /// Indicate if a file has MapInfo. Default is false, derived classes
  /// can override this.
  //-----------------------------------------------------------------------

  virtual bool has_map_info() const { return false; }

  //-----------------------------------------------------------------------
  /// Indicate if this file type can set MapInfo. Default is false,
  /// derived class can override this.
  //-----------------------------------------------------------------------

  virtual bool can_set_map_info() const { return false; }

  //-----------------------------------------------------------------------
  /// Return MapInfo. Default is to throw an exception since this isn't
  /// supported, derived classes can override this.
  //-----------------------------------------------------------------------

  virtual MapInfo map_info() const { throw Exception("Not implemented"); }

  //-----------------------------------------------------------------------
  /// Set MapInfo. Default is to throw an exception since this isn't
  /// supported, derived classes can override this.
  //-----------------------------------------------------------------------

  virtual void map_info(const MapInfo& UNUSED(M))
  {
    throw Exception("Not implemented");
  }

  //-----------------------------------------------------------------------
  /// Read a subset of the data, and convert to int.
  //-----------------------------------------------------------------------

  virtual void read_int(const std::array<index, D>& Min_index,
                        const std::array<index, D>& Max_index,
                        int* Res) const = 0;

  //-----------------------------------------------------------------------
  /// Read a subset of the data, and convert to double.
  //-----------------------------------------------------------------------

  virtual void read_double(const std::array<index, D>& Min_index,
                           const std::array<index, D>& Max_index,
                           double* Res) const = 0;

  //-----------------------------------------------------------------------
  /// Convert an int to type T, and write to file.
  //-----------------------------------------------------------------------

  virtual void write_int(const std::array<index, D>& Index, int Val) = 0;

  //-----------------------------------------------------------------------
  /// Convert a double to type T, and write to file.
  //-----------------------------------------------------------------------

  virtual void write_double(const std::array<index, D>& Index, double Val) = 0;

  //-----------------------------------------------------------------------
  /// Write a subset of the data, converted from int.
  //-----------------------------------------------------------------------

  virtual void write_int_arr(const std::array<index, D>& Min_index,
                             const std::array<index, D>& Max_index,
                             const int* V) = 0;

  //-----------------------------------------------------------------------
  /// Read a subset of the data, and convert to double.
  //-----------------------------------------------------------------------

  virtual void write_double_arr(const std::array<index, D>& Min_index,
                                const std::array<index, D>& Max_index,
                                const double* V) = 0;

protected:
  std::array<index, D> size_{}; ///< File size
  // Atomic: with shared tiles, threads count their reads while another
  // may read the count.
  mutable std::atomic<unsigned int> number_swap_{};
  ///< Number of swaps that have
  ///occured.
  unsigned int number_tile_{};
  std::array<index, D> tile_size_{};
  ///< Nominal size of tile.
  GEOCAL_SERIALIZABLE_SPLIT();
};

/****************************************************************/ /**
  This class is used to handle reading and writing a file using
  tiles. 

  It is common for files to be stored as a set of tiles. This class
  handles all of the book keeping needed to make these files seem like
  they are all in memory at one time. We automatically handle the
  swapping to and from disk as needed.

  This is an abstract based class, a derived class needs to supply
  the actual read and write methods used by this class.

  Note that it is imperative that derived class provide a destructor
  that calls flush. We can not call virtual functions of derived
  classes from a destructor in the base class, because the virtual
  table for the derived class has already been destroyed by the time
  we get to the destructor in this class (see Stroustrup 3rd edition,
  4.3 for details). This means that the derived class needs to handle
  flushing of the data to disk, by a call to flush().

  Note that the tile size is not required to evenly divide the file
  size, in this case we just have tiles on the edges that aren't the
  full size.

  A read only file can instead share its tiles between threads
  (Shared_tiles, set by the derived class; see SharedTileCache): each
  thread keeps its own last Number_tile tiles, and a tile is read once
  for all of them. Used from one thread, it reads the same tiles as the
  default. Writing (the non const operator(), write and write_ptr)
  throws for such a file.

  Thread safety: by default not safe for use from several threads at
  once, even for reading through the const functions: reading swaps
  tiles in and out (tile_, next_swap_, number_swap_) without a lock.
  This applies to everything built on it: RasterImageTiledFile,
  GdalRasterImage (Gdal), VicarTiledFile and VicarRasterImage, and the
  DEMs that read through them. With Shared_tiles, the tile handling is
  safe to use from several threads at once (the const functions apart
  from clear_tile, which needs exclusive use); whether a file is, also
  depends on the derived class's read_tile.
*******************************************************************/

template<class T, std::size_t D> class TiledFile : public TiledFileBase<D> {
public:
  TiledFile(const TiledFile&) = delete;
  TiledFile& operator=(const TiledFile&) = delete;
  ~TiledFile() override = default;
  //-----------------------------------------------------------------------
  /// Data type for index (e.g., int).
  //-----------------------------------------------------------------------

  using index = TiledFileBase<D>::index;

  //-----------------------------------------------------------------------
  /// Reference type.
  //-----------------------------------------------------------------------

  using reference = TiledFileReference<T>;

  //-----------------------------------------------------------------------
  /// Const reference type.
  //-----------------------------------------------------------------------

  using const_reference = const T&;

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  TiledFile(const std::array<index, D>& File_size,
            const std::array<index, D>& Tile_size, unsigned int Number_tile = 4,
            bool Shared_tiles = false)
  {
    initialize(File_size, Tile_size, Number_tile, Shared_tiles);
  }

  //-----------------------------------------------------------------------
  /// True if the tiles are shared between threads (a read only file,
  /// see the class comment).
  //-----------------------------------------------------------------------

  bool shared_tiles() const { return static_cast<bool>(shared_); }

  bool holds_real_values() const override
  {
    return std::is_floating_point_v<T>;
  }

  //-----------------------------------------------------------------------
  /// Flush data to disk.
  //-----------------------------------------------------------------------

  void flush() const override
  {
    using Tl = Tile<T, D>;
    for(Tl& t : tile_) {
      if(t.changed) {
        try {
          write_tile(t.min_index(), t.max_index(), t.data_ptr());
        } catch(...) {
          // A tile that can't be written is dropped, so the cache
          // matches the file and a later flush (a destructor's, say)
          // doesn't try it again (finding 74).
          drop_tile(t);
          throw;
        }
        t.changed = false;
      }
    }
  }

  /// Access data at given location. Note that only the operator() with
  /// the correct number of arguments should be called.
  reference operator()(index I1)
  {
    std::array<index, D> a = {{I1}};
    return (*this)(a);
  }
  const_reference operator()(index I1) const
  {
    std::array<index, D> a = {{I1}};
    return (*this)(a);
  }
  reference operator()(index I1, index I2)
  {
    std::array<index, D> a = {{I1, I2}};
    return (*this)(a);
  }
  const_reference operator()(index I1, index I2) const
  {
    std::array<index, D> a = {{I1, I2}};
    return (*this)(a);
  }
  reference operator()(index I1, index I2, index I3)
  {
    std::array<index, D> a = {{I1, I2, I3}};
    return (*this)(a);
  }
  const_reference operator()(index I1, index I2, index I3) const
  {
    std::array<index, D> a = {{I1, I2, I3}};
    return (*this)(a);
  }
  reference operator()(index I1, index I2, index I3, index I4)
  {
    std::array<index, D> a = {{I1, I2, I3, I4}};
    return (*this)(a);
  }
  const_reference operator()(index I1, index I2, index I3, index I4) const
  {
    std::array<index, D> a = {{I1, I2, I3, I4}};
    return (*this)(a);
  }
  reference operator()(index I1, index I2, index I3, index I4, index I5)
  {
    std::array<index, D> a = {{I1, I2, I3, I4, I5}};
    return (*this)(a);
  }
  const_reference operator()(index I1, index I2, index I3, index I4,
                             index I5) const
  {
    std::array<index, D> a = {{I1, I2, I3, I4, I5}};
    return (*this)(a);
  }
  reference operator()(index I1, index I2, index I3, index I4, index I5,
                       index I6)
  {
    std::array<index, D> a = {{I1, I2, I3, I4, I5, I6}};
    return (*this)(a);
  }
  const_reference operator()(index I1, index I2, index I3, index I4, index I5,
                             index I6) const
  {
    std::array<index, D> a = {{I1, I2, I3, I4, I5, I6}};
    return (*this)(a);
  }
  reference operator()(index I1, index I2, index I3, index I4, index I5,
                       index I6, index I7)
  {
    std::array<index, D> a = {{I1, I2, I3, I4, I5, I6, I7}};
    return (*this)(a);
  }
  const_reference operator()(index I1, index I2, index I3, index I4, index I5,
                             index I6, index I7) const
  {
    std::array<index, D> a = {{I1, I2, I3, I4, I5, I6, I7}};
    return (*this)(a);
  }
  reference operator()(index I1, index I2, index I3, index I4, index I5,
                       index I6, index I7, index I8)
  {
    std::array<index, D> a = {{I1, I2, I3, I4, I5, I6, I7, I8}};
    return (*this)(a);
  }
  const_reference operator()(index I1, index I2, index I3, index I4, index I5,
                             index I6, index I7, index I8) const
  {
    std::array<index, D> a = {{I1, I2, I3, I4, I5, I6, I7, I8}};
    return (*this)(a);
  }

  //-----------------------------------------------------------------------
  /// Return data referenced at the given index. This can be assigned to
  /// write data.
  //-----------------------------------------------------------------------

  reference operator()(const std::array<index, D>& Index)
  {
    if(shared_)
      return TiledFileReference<T>(shared_get(Index));
    Tile<T, D>& t = swap(Index);
    return TiledFileReference<T>(t(Index), t.changed);
  }

  //-----------------------------------------------------------------------
  /// Return data referenced at the given index.
  //-----------------------------------------------------------------------

  const_reference operator()(const std::array<index, D>& Index) const
  {
    if(!shared_)
      return swap(Index)(Index);
    return shared_get(Index);
  }

  //-----------------------------------------------------------------------
  /// Read a subset of the data.
  //-----------------------------------------------------------------------

  virtual void read_ptr(const std::array<index, D>& Min_index,
                        const std::array<index, D>& Max_index, T* Res) const
  {
    for(std::size_t i = 0; i < D; ++i)
      if(Min_index[i] < 0 || Min_index[i] >= Max_index[i] ||
         Max_index[i] > TiledFileBase<D>::size()[i]) {
        Exception e("Min_index or Max_index is out of range\n");
        e << "i: " << i << "\n"
          << "Min_index[i]: " << Min_index[i] << "\n"
          << "Max_index[i]: " << Max_index[i] << "\n"
          << "TiledFileBase<D>::size()[i]: " << TiledFileBase<D>::size()[i]
          << "\n";
        throw e;
      }

    // We read from disk, so first write out any tiles that have
    // changed (otherwise we would miss data written but not yet
    // flushed). Only our tiles: a subclass's flush may also flush its
    // library's cache (GDAL's FlushCache), which reads through that
    // library don't need, and which would drop its cached blocks on
    // every read (a decompress per small read of a compressed file).
    TiledFile<T, D>::flush();
    read_tile(Min_index, Max_index, Res);
  }

  //-----------------------------------------------------------------------
  /// Write a subset of the data.
  //-----------------------------------------------------------------------

  virtual void write_ptr(const std::array<index, D>& Min_index,
                         const std::array<index, D>& Max_index,
                         const T* V) const
  {
    for(std::size_t i = 0; i < D; ++i)
      if(Min_index[i] < 0 || Min_index[i] >= Max_index[i] ||
         Max_index[i] > TiledFileBase<D>::size()[i]) {
        Exception e("Min_index or Max_index is out of range\n");
        e << "i: " << i << "\n"
          << "Min_index[i]: " << Min_index[i] << "\n"
          << "Max_index[i]: " << Max_index[i] << "\n"
          << "TiledFileBase<D>::size()[i]: " << TiledFileBase<D>::size()[i]
          << "\n";
        throw e;
      }

    if(shared_)
      throw_shared_write();
    // Write out changed tiles first, so they don't later overwrite
    // what we write here (only our tiles, as in read_ptr). Then drop
    // the cached tiles we overlap, which no longer match the file.
    TiledFile<T, D>::flush();
    write_tile(Min_index, Max_index, V);
    using Tl = Tile<T, D>;
    std::array<index, D> empty{};
    for(Tl& t : tile_) {
      bool overlap = true;
      for(std::size_t i = 0; i < D; ++i)
        if(t.min_index()[i] >= Max_index[i] || t.max_index()[i] <= Min_index[i])
          overlap = false;
      if(overlap)
        t.swap(empty, empty);
    }
  }

  //-----------------------------------------------------------------------
  /// Read a subset of the data.
  //-----------------------------------------------------------------------

  blitz::Array<T, static_cast<int>(D)>
  read(const std::array<index, D>& Min_index,
       const std::array<index, D>& Max_index) const
  {
    blitz::TinyVector<int, static_cast<int>(D)> sz;
    for(std::size_t i = 0; i < D; ++i) {
      if(Min_index[i] < 0 || Min_index[i] >= Max_index[i] ||
         Max_index[i] > TiledFileBase<D>::size()[i]) {
        Exception e("Min_index or Max_index is out of range\n");
        e << "i: " << i << "\n"
          << "Min_index[i]: " << Min_index[i] << "\n"
          << "Max_index[i]: " << Max_index[i] << "\n"
          << "TiledFileBase<D>::size()[i]: " << TiledFileBase<D>::size()[i]
          << "\n";
        throw e;
      }
      sz(static_cast<unsigned>(i)) =
          static_cast<int>(Max_index[i] - Min_index[i]);
    }
    blitz::Array<T, static_cast<int>(D)> res(sz);
    read_ptr(Min_index, Max_index, res.data());
    return res;
  }

  //-----------------------------------------------------------------------
  /// Write a subset of the data.
  //-----------------------------------------------------------------------

  void write(const std::array<index, D>& Min_index,
             const blitz::Array<T, static_cast<int>(D)>& V) const
  {
    // write_ptr needs contiguous data in C order.
    blitz::Array<T, static_cast<int>(D)> vc = to_c_order_const(V);
    std::array<index, D> max_index{};
    for(std::size_t i = 0; i < D; ++i) {
      max_index[i] = Min_index[i] + vc.extent(static_cast<int>(i));
      if(Min_index[i] < 0 || Min_index[i] >= max_index[i] ||
         max_index[i] > TiledFileBase<D>::size()[i]) {
        Exception e("Min_index or Max_index is out of range\n");
        e << "i: " << i << "\n"
          << "Min_index[i]: " << Min_index[i] << "\n"
          << "max_index[i]: " << max_index[i] << "\n"
          << "TiledFileBase<D>::size()[i]: " << TiledFileBase<D>::size()[i]
          << "\n";
        throw e;
      }
    }
    write_ptr(Min_index, max_index, vc.data());
  }

  //-----------------------------------------------------------------------
  /// Number of tiles
  //-----------------------------------------------------------------------

  int number_tile() const
  {
    return static_cast<int>(TiledFileBase<D>::number_tile_);
  }

  //-----------------------------------------------------------------------
  /// Get data an convert to integer.
  //-----------------------------------------------------------------------

  int get_int(const std::array<index, D>& Index) const override
  {
    return static_cast<int>((*this)(Index));
  }

  //-----------------------------------------------------------------------
  /// Get data an convert to double.
  //-----------------------------------------------------------------------

  double get_double(const std::array<index, D>& Index) const override
  {
    return static_cast<double>((*this)(Index));
  }

  //-----------------------------------------------------------------------
  /// A Reader for the calling thread (see TiledFileBase::Reader): with
  /// shared tiles, the thread's tiles found once.
  //-----------------------------------------------------------------------

  std::unique_ptr<typename TiledFileBase<D>::Reader> reader() const override
  {
    return std::make_unique<TiledReader>(*this);
  }

  //-----------------------------------------------------------------------
  /// Read a subset of the data, and convert to int.
  //-----------------------------------------------------------------------

  void read_int(const std::array<index, D>& Min_index,
                const std::array<index, D>& Max_index, int* Res) const override
  {
    blitz::Array<T, static_cast<int>(D)> dat = read(Min_index, Max_index);
    for(const T* i = dat.data(); i != dat.data() + dat.size(); ++i, ++Res)
      *Res = static_cast<int>(*i);
  }

  //-----------------------------------------------------------------------
  /// Read a subset of the data, and convert to double.
  //-----------------------------------------------------------------------

  void read_double(const std::array<index, D>& Min_index,
                   const std::array<index, D>& Max_index,
                   double* Res) const override
  {
    blitz::Array<T, static_cast<int>(D)> dat = read(Min_index, Max_index);
    for(const T* i = dat.data(); i != dat.data() + dat.size(); ++i, ++Res)
      *Res = static_cast<double>(*i);
  }

  //-----------------------------------------------------------------------
  /// Convert an int to type T, and write to file.
  //-----------------------------------------------------------------------

  void write_int(const std::array<index, D>& Index, int Val) override
  {
    (*this)(Index) = static_cast<T>(Val);
  }

  //-----------------------------------------------------------------------
  /// Convert an int to type T, and write to file.
  //-----------------------------------------------------------------------

  void write_int_arr(const std::array<index, D>& Min_index,
                     const std::array<index, D>& Max_index,
                     const int* V) override
  {
    blitz::TinyVector<int, static_cast<int>(D)> sz;
    for(std::size_t i = 0; i < D; ++i)
      sz(static_cast<unsigned>(i)) =
          static_cast<int>(Max_index[i] - Min_index[i]);
    blitz::Array<T, static_cast<int>(D)> dat(sz);
    for(T* i = dat.data(); i != dat.data() + dat.size(); ++i, ++V)
      *i = static_cast<T>(*V);
    write(Min_index, dat);
  }

  //-----------------------------------------------------------------------
  /// Convert a double to type T, and write to file.
  //-----------------------------------------------------------------------

  void write_double(const std::array<index, D>& Index, double Val) override
  {
    (*this)(Index) = static_cast<T>(Val);
  }

  //-----------------------------------------------------------------------
  /// Convert a double to type T, and write to file.
  //-----------------------------------------------------------------------

  void write_double_arr(const std::array<index, D>& Min_index,
                        const std::array<index, D>& Max_index,
                        const double* V) override
  {
    blitz::TinyVector<int, static_cast<int>(D)> sz;
    for(std::size_t i = 0; i < D; ++i)
      sz(static_cast<unsigned>(i)) =
          static_cast<int>(Max_index[i] - Min_index[i]);
    blitz::Array<T, static_cast<int>(D)> dat(sz);
    for(T* i = dat.data(); i != dat.data() + dat.size(); ++i, ++V)
      *i = static_cast<T>(*V);
    write(Min_index, dat);
  }

protected:
  //-----------------------------------------------------------------------
  /// Default constructor. Derived classes need to call initialize
  /// before they are done with their constructor.
  //-----------------------------------------------------------------------

  TiledFile() = default;

  //-----------------------------------------------------------------------
  /// Finish initializing the object.
  //-----------------------------------------------------------------------

  void initialize(const std::array<index, D>& File_size,
                  const std::array<index, D>& Tile_size,
                  unsigned int Number_tile = 4, bool Shared_tiles = false)
  {
    for(std::size_t i = 0; i < D; ++i) {
      range_min_check(File_size[i], static_cast<index>(1));
      range_min_check(Tile_size[i], static_cast<index>(1));
    }
    TiledFileBase<D>::size_ = File_size;
    TiledFileBase<D>::number_tile_ = Number_tile;
    TiledFileBase<D>::tile_size_ = Tile_size;
    TiledFileBase<D>::reset_number_swap();
    if(Shared_tiles) {
      shared_ = std::make_unique<SharedTileCache<T, D>>(
          File_size, Tile_size, static_cast<int>(Number_tile),
          &(TiledFileBase<D>::number_swap_));
      tile_.clear();
    } else {
      shared_.reset();
      tile_.resize(Number_tile);
    }
    next_swap_ = tile_.begin();
  }

  //-----------------------------------------------------------------------
  /// Read a tile from disk. Derived classes need to supply this function.
  //-----------------------------------------------------------------------

  virtual void read_tile(const std::array<index, D>& Min_index,
                         const std::array<index, D>& Max_index,
                         T* Res) const = 0;

  //-----------------------------------------------------------------------
  /// Empty a tile (no data, not changed), after a read or write of it
  /// failed.
  //-----------------------------------------------------------------------

  static void drop_tile(Tile<T, D>& Til)
  {
    std::array<index, D> empty{};
    Til.swap(empty, empty);
  }

  //-----------------------------------------------------------------------
  /// Return reference to tile that contains item pointed to by Index,
  /// performing a swap if necessary
  //-----------------------------------------------------------------------

  Tile<T, D>& swap(const std::array<index, D>& Index) const
  {
    //-----------------------------------------------------------------------
    // Check to see if data in in cache, before doing any other checking.
    //-----------------------------------------------------------------------

    using Tl = Tile<T, D>;
    for(Tl& t : tile_) {
      if(t.in_tile(Index))
        return t;
    }

    //-----------------------------------------------------------------------
    // Now, we have the more complicated case of needed to read in data.
    //-----------------------------------------------------------------------

    //---------------------------------------------------------------------------
    // REQUIRE: Index[i] < size(i).
    //---------------------------------------------------------------------------

    std::array<index, D> min_index{};
    std::array<index, D> max_index{};
    for(std::size_t i = 0; i < D; ++i) {
      range_check(Index[i], static_cast<index>(0), TiledFileBase<D>::size_[i]);
      min_index[i] = (Index[i] / TiledFileBase<D>::tile_size_[i]) *
                     TiledFileBase<D>::tile_size_[i];
      max_index[i] = min_index[i] + TiledFileBase<D>::tile_size_[i];
      if(max_index[i] > TiledFileBase<D>::size_[i])
        max_index[i] = TiledFileBase<D>::size_[i];
    }

    //-----------------------------------------------------------------------
    // Write out tile to be swapped, if it has changed.
    //-----------------------------------------------------------------------

    if((*next_swap_).changed) {
      try {
        write_tile((*next_swap_).min_index(), (*next_swap_).max_index(),
                   (*next_swap_).data_ptr());
      } catch(...) {
        // As in flush: drop the tile that can't be written.
        drop_tile(*next_swap_);
        throw;
      }
      (*next_swap_).changed = false;
    }

    //-----------------------------------------------------------------------
    // Read in tile. If any problems occur, reset the tile to empty before
    // exiting (so it doesn't contain bad data).
    //-----------------------------------------------------------------------

    try {
      (*next_swap_).swap(min_index, max_index);
      read_tile(min_index, max_index, (*next_swap_).data_ptr());
    } catch(...) {
      drop_tile(*next_swap_);
      throw;
    }

    //-----------------------------------------------------------------------
    // Increment next_swap, and return old value.
    //-----------------------------------------------------------------------

    typename std::vector<Tile<T, D>>::iterator result = next_swap_;
    next_swap_++;
    if(next_swap_ == tile_.end())
      next_swap_ = tile_.begin();
    ++TiledFileBase<D>::number_swap_;
#ifdef DIAGNOSTIC
    if(TiledFileBase<D>::number_swap_ % 100 == 0)
      std::cerr << "Swap count: " << TiledFileBase<D>::number_swap_
                << " for object at address " << this << "\n";
#endif
    return *result;
  }

  //-----------------------------------------------------------------------
  /// Clear out tiles, useful if something has changed to make cache
  /// data invalid (e.g., we changed the band we are looking at).
  //-----------------------------------------------------------------------

  virtual void clear_tile() const
  {
    if(shared_) {
      shared_->clear();
      return;
    }
    std::array<index, D> min_index{};
    for(std::size_t i = 0; i < D; ++i)
      min_index[i] = 0;
    using Tl = Tile<T, D>;
    for(Tl& t : tile_)
      t.swap(min_index, min_index);
  }

  //-----------------------------------------------------------------------
  /// Write a tile to disk. Derived classes need to supply this function.
  //-----------------------------------------------------------------------

  virtual void write_tile(const std::array<index, D>& Min_index,
                          const std::array<index, D>& Max_index,
                          const T* V) const = 0;
protected:
  //-----------------------------------------------------------------------
  /// The shared tiles (for tests and diagnostics). Throws if the tiles
  /// aren't shared.
  //-----------------------------------------------------------------------

  const SharedTileCache<T, D>& shared_cache() const
  {
    if(!shared_)
      throw Exception("This TiledFile's tiles aren't shared");
    return *shared_;
  }
private:
  class TiledReader final : public TiledFileBase<D>::Reader {
  public:
    explicit TiledReader(const TiledFile<T, D>& F)
      : TiledFileBase<D>::Reader(F), f_(F)
    {
      if(F.shared_)
        shared_.emplace(*F.shared_);
    }
    double get_double(const std::array<index, D>& Index) const override
    {
      return static_cast<double>(at(Index));
    }
    double interpolate(double I1, double I2) const override
    {
      if constexpr(D == 2)
        return bilinear_interpolate(
            [this](int I, int J) {
              return static_cast<double>(at(std::array<index, D>{{I, J}}));
            },
            I1, I2);
      else
        return TiledFileBase<D>::Reader::interpolate(I1, I2);
    }
  private:
    const T& at(const std::array<index, D>& Index) const
    {
      if(!shared_)
        return f_(Index);
      return shared_->get(
          Index, [this](const std::array<index, D>& Min_index,
                        const std::array<index, D>& Max_index,
                        T* Res) { f_.read_tile(Min_index, Max_index, Res); });
    }
    const TiledFile<T, D>& f_;
    std::optional<typename SharedTileCache<T, D>::Reader> shared_;
  };
  const_reference shared_get(const std::array<index, D>& Index) const
  {
    return shared_->get(Index,
                        [this](const std::array<index, D>& Min_index,
                               const std::array<index, D>& Max_index, T* Res) {
                          read_tile(Min_index, Max_index, Res);
                        });
  }
  [[noreturn]] static void throw_shared_write()
  {
    tiled_file_throw_shared_write();
  }
  std::unique_ptr<SharedTileCache<T, D>> shared_;
  ///< Shared tiles, for a read only file. Null otherwise.
  mutable std::vector<Tile<T, D>>::iterator next_swap_;
  ///< Next tile to be swapped.
  mutable std::vector<Tile<T, D>> tile_;
  ///< Tiles
  GEOCAL_SERIALIZABLE_SPLIT();
};

// Can't pass template with a "," in it to the BOOST macros. There are
// ways around this, but easiest to just use a typedef.
using TiledFile_int_2 = TiledFile<int, 2>;
using TiledFile_float_2 = TiledFile<float, 2>;

}

GEOCAL_EXPORT_KEY(TiledFileBase<2>);
GEOCAL_EXPORT_KEY(TiledFile_int_2);
GEOCAL_EXPORT_KEY(TiledFile_float_2);
