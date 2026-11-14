#pragma once
#include <blitz/array.h>
#include <boost/array.hpp>
#include <cstddef>

namespace GeoCal {

/****************************************************************/ /**
  This is used by TiledFile to maintain a tile of data.

  This class has two jobs:
  -# Maintain the actual tile data.
  -# Keep track of if the data has been changed and needs to be
  written to disk.

  The data is a blitz::Array whose lower bounds are the tile's
  position in the file, so you index data the same way you would a
  file (e.g., to read (100, 200) in a file, you use (*this)(index)
  with index (100, 200) for the appropriate tile). The data is
  contiguous, in C order, so data_ptr() can be handed to code that
  reads or writes the whole tile.
*******************************************************************/

template<class T, std::size_t D> class Tile {
public:
  //-----------------------------------------------------------------------
  /// Data type for index (e.g., int).
  //-----------------------------------------------------------------------

  using index = std::ptrdiff_t;

  //-----------------------------------------------------------------------
  /// Indicates if the data has been changed and needs to be written out
  /// to disk.
  //-----------------------------------------------------------------------

  bool changed{false};

  //-----------------------------------------------------------------------
  /// The data. The lower bounds of this are set so this matches the
  /// indexing of the file.
  //-----------------------------------------------------------------------

  blitz::Array<T, static_cast<int>(D)> data;

  //-----------------------------------------------------------------------
  /// Element at the given (file) index, which must be in the tile.
  //-----------------------------------------------------------------------

  T& operator()(const boost::array<index, D>& Index)
  {
    return data(to_tiny(Index));
  }
  const T& operator()(const boost::array<index, D>& Index) const
  {
    return data(to_tiny(Index));
  }

  //-----------------------------------------------------------------------
  /// Pointer to the first element (the one at min_index()).
  //-----------------------------------------------------------------------

  T* data_ptr() { return data.data(); }

  //-----------------------------------------------------------------------
  /// Test the given index to see if it is in this tile or not.
  //-----------------------------------------------------------------------

  bool in_tile(const boost::array<index, D>& Index) const
  {
    for(std::size_t i = 0; i < D; ++i) {
      int r = static_cast<int>(i);
      if(Index[i] < data.lbound(r) ||
         Index[i] >= static_cast<index>(data.lbound(r)) + data.extent(r))
        return false;
    }
    return true;
  }

  //-----------------------------------------------------------------------
  /// Swap range of data. The contents are left undefined (the caller
  /// reads the new tile into them).
  //-----------------------------------------------------------------------

  void swap(const boost::array<index, D>& Min_index,
            const boost::array<index, D>& Max_index)
  {
    blitz::TinyVector<int, static_cast<int>(D)> sz;
    for(std::size_t i = 0; i < D; ++i)
      sz(static_cast<unsigned>(i)) =
          static_cast<int>(Max_index[i] - Min_index[i]);
    data.resize(sz);
    data.reindexSelf(to_tiny(Min_index));
    changed = false;
  }

  //-----------------------------------------------------------------------
  /// Return minimum index.
  //-----------------------------------------------------------------------

  boost::array<index, D> min_index() const
  {
    boost::array<index, D> res{};
    for(std::size_t i = 0; i < D; ++i)
      res[i] = data.lbound(static_cast<int>(i));
    return res;
  }

  //-----------------------------------------------------------------------
  /// Return maximum index.
  //-----------------------------------------------------------------------

  boost::array<index, D> max_index() const
  {
    boost::array<index, D> res{};
    for(std::size_t i = 0; i < D; ++i) {
      int r = static_cast<int>(i);
      res[i] = static_cast<index>(data.lbound(r)) + data.extent(r);
    }
    return res;
  }

  //-----------------------------------------------------------------------
  /// Constructor
  //-----------------------------------------------------------------------

  Tile() = default;

  //-----------------------------------------------------------------------
  /// Copies are deep (copying a blitz::Array shares its data).
  //-----------------------------------------------------------------------

  Tile(const Tile& V) : changed(V.changed), data(V.data.copy()) {}
  Tile& operator=(const Tile& V)
  {
    if(this != &V) {
      changed = V.changed;
      data.reference(V.data.copy());
    }
    return *this;
  }
  Tile(Tile&& V) noexcept = default;
  Tile& operator=(Tile&& V) noexcept = default;
  ~Tile() = default;
private:
  static blitz::TinyVector<int, static_cast<int>(D)>
  to_tiny(const boost::array<index, D>& Index)
  {
    blitz::TinyVector<int, static_cast<int>(D)> res;
    for(std::size_t i = 0; i < D; ++i)
      res(static_cast<unsigned>(i)) = static_cast<int>(Index[i]);
    return res;
  }
};
}
