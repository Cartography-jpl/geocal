#pragma once
#include "printable.h"
#include "image_coordinate.h"
#include "geocal_exception.h"
#include "map_info.h"
#include "geocal_rpc.h"
#include "rsm.h"
#include "blitz_mdspan.h"
#include "bilinear_interpolate.h"
#include <memory>
#include <blitz/array.h>
#include <vector>
#include <cmath>
#include <type_traits>

namespace GeoCal {
class RasterImageTileIterator;

//-----------------------------------------------------------------------
/// A region of an image to read into (RasterImage::read_into): Number
/// line x Number sample ints, any (non-negative) strides, so it can be
/// part of a bigger buffer (a tile of a blitz array, a numpy slice, the
/// inside of read_with_pad). A plain row-major mdspan converts to it.
//-----------------------------------------------------------------------

using RasterView = strided_mdspan<int, 2>;

//-----------------------------------------------------------------------
/// Data to write to an image (RasterImage::write_from), ints or doubles.
//-----------------------------------------------------------------------

using ConstRasterView = strided_mdspan<const int, 2>;
using ConstRasterViewDouble = strided_mdspan<const double, 2>;

//-----------------------------------------------------------------------
/// For implementations of read_into and write_from: a blitz array using
/// the memory of V (no copy, any strides), to assign to or from. It
/// doesn't own the memory: use it only during the call. A view of
/// const data is only for reading, although blitz has no const element
/// type.
//-----------------------------------------------------------------------

template<class T>
blitz::Array<std::remove_const_t<T>, 2>
raster_view_blitz(const strided_mdspan<T, 2>& V)
{
  using U = std::remove_const_t<T>;
  return to_blitz(
      strided_mdspan<U, 2>(const_cast<U*>(V.data_handle()), V.mapping()));
}

//-----------------------------------------------------------------------
/// True if V is row major and contiguous, so its pointer can go to a C
/// library that wants extent(0) * extent(1) values, one row after
/// another.
//-----------------------------------------------------------------------

template<class M> bool is_row_major_contiguous(const M& V)
{
  if(V.extent(0) == 0 || V.extent(1) == 0)
    return true;
  return (V.extent(1) == 1 || V.stride(1) == 1) &&
         (V.extent(0) == 1 || V.stride(0) == V.extent(1));
}

//-----------------------------------------------------------------------
/// For an implementation of read_into on top of a library that reads
/// into a contiguous row-major buffer (VICAR, GDAL, HDF): call
/// F(int* Buf) to fill Res's extent(0) * extent(1) values. Buf is Res's
/// memory if Res is contiguous and row major, otherwise a temporary
/// copied into Res afterwards.
//-----------------------------------------------------------------------

template<class F> void read_contiguous(const RasterView& Res, F&& f)
{
  if(is_row_major_contiguous(Res)) {
    f(Res.data_handle());
    return;
  }
  blitz::Array<int, 2> tmp(static_cast<int>(Res.extent(0)),
                           static_cast<int>(Res.extent(1)));
  f(tmp.data());
  raster_view_blitz(Res) = tmp;
}

//-----------------------------------------------------------------------
/// The write side of read_contiguous: call F(const T* Buf) with V's
/// values, one row after another (V's memory if it is contiguous and
/// row major, otherwise a copy).
//-----------------------------------------------------------------------

template<class T, class F>
void write_contiguous(const strided_mdspan<const T, 2>& V, F&& f)
{
  if(is_row_major_contiguous(V)) {
    f(V.data_handle());
    return;
  }
  // A new blitz array is row major and contiguous.
  blitz::Array<T, 2> tmp(static_cast<int>(V.extent(0)),
                         static_cast<int>(V.extent(1)));
  tmp = raster_view_blitz(V);
  f(static_cast<const T*>(tmp.data()));
}

/****************************************************************/ /**
  This is a general image class. Conceptually, an image is just a two
  dimensional array of integers, although it is not necessarily
  implemented this way. This is an abstract class, containing behavior
  common to all images. It handles keeping track of the size of the
  image, but all other behaviour needs to be defined by subclasses.
 
  It is common for Raster data to be stored on disk as a series of
  tiles. It can be significantly more efficient to access and write
  the data in tiles. To support this, we provide a "preferred" tile
  size given by number_tile_line() and number_tile_sample(). Classes
  using a RasterImage are free to ignore this tiling - data can be
  read and written in any order desired, and the only impact of tiles
  is in the performance.
  
  It is very common to want to step through a file
  "efficiently". There is a macro "RASTER_FOREACH(Img, IND1, IND2)"
  that steps through a given raster image, setting the index variable
  IND1 and IND2 to the line and samples. This steps through by tiles,
  so it avoids reading the same tile multiple times. If you need to
  step through by tiles (rather than looping through all line and
  samples), the class RasterImageTileIterator can be used. 
 
  The default tile size is the entire image, derived classes can
  supply other values if desired.

  The pixel convention (Phase 11 decision D2), which every class and
  every user of an image follows: pixel i covers [i - 0.5, i + 0.5),
  with its centre at i. So
  - a point read or interpolation (interpolate) is valid at every pixel
    centre, 0 to number_line() - 1 and 0 to number_sample() - 1
    inclusive;
  - the area of the image is lines -0.5 to number_line() - 0.5 and
    samples -0.5 to number_sample() - 0.5 (pixel_area_contains): a
    point in the outer half of an edge pixel is inside the image. Where
    a value is needed there (a resampler), it is handled the same at
    both edges: one sided, the value of the edge centre
    (clamp_to_centres);
  - the corners of the image are at (-0.5, -0.5) and (number_line() -
    0.5, number_sample() - 0.5); the corner pixels' centres are at (0,
    0) and (number_line() - 1, number_sample() - 1).
  MapInfo uses the same convention for its pixels.

  A RasterImage may or may not have a Rpc, Rsm, or MapInfo associated with
  it. You can query has_rpc(), has_rsm(), and has_mapinfo() to find
  out if it has this metadata, and if it does you can access this by
  rpc(), rsm() and map_info().

  Thread safety: depends on the derived class. Reading is usually not
  safe from several threads at once, even through the const functions:
  most images that read a file or calculate their data cache a tile in
  mutable members without a lock (TiledFile and the classes built on it,
  CalcRaster, RasterMultifile). To use the data from several threads,
  read it into an array in one thread and share that (as Resampler
  does). MemoryRasterImage can be read from several threads. Writing
  needs exclusive access.
*******************************************************************/

class RasterImage : public Printable<RasterImage> {
public:
  //-----------------------------------------------------------------------
  /// This does a bilinear interpolation of the data for fractional
  /// Line and Sample, valid from the first pixel centre to the last, 0
  /// to number_line() - 1 and 0 to number_sample() - 1 inclusive (see
  /// the pixel convention above).
  //-----------------------------------------------------------------------

  double interpolate(double Line, double Sample) const
  {
    range_check_inclusive(Line, 0.0, static_cast<double>(number_line() - 1));
    range_check_inclusive(Sample, 0.0,
                          static_cast<double>(number_sample() - 1));
    return unchecked_interpolate(Line, Sample);
  }

  //-----------------------------------------------------------------------
  /// This does a bilinear interpolation of the data for fractional
  /// Line and Sample. This does not do range checking.
  //-----------------------------------------------------------------------

  double unchecked_interpolate(double Line, double Sample) const
  {
    return bilinear_interpolate(
        [this](int I, int J) { return unchecked_read_double(I, J); }, Line,
        Sample);
  }

  /****************************************************************/ /**
    Reads for one thread, for a run of reads (a row or tile of an
    algorithm's output): unchecked_read_double and
    unchecked_interpolate, the same values as the image's. An image
    whose per pixel read has a per read cost a run can skip (finding
    the thread's tiles in a file with shared tiles) overrides
    RasterImage::reader; the default calls the image.

    Use a Reader only in the thread that made it, only while the image
    exists, and not across a write to the image or anything that drops
    its tiles (clear_tile; for a tiled image that is undefined
    behaviour, not just stale values: the thread's tiles are freed).
  *******************************************************************/

  class Reader {
  public:
    explicit Reader(const RasterImage& Img) : img_(Img) {}
    virtual ~Reader() = default;
    Reader(const Reader&) = delete;
    Reader& operator=(const Reader&) = delete;
    virtual double unchecked_read_double(int Line, int Sample) const
    {
      return img_.unchecked_read_double(Line, Sample);
    }
    virtual double unchecked_interpolate(double Line, double Sample) const
    {
      return img_.unchecked_interpolate(Line, Sample);
    }
  private:
    const RasterImage& img_;
  };

  //-----------------------------------------------------------------------
  /// A Reader for the calling thread.
  //-----------------------------------------------------------------------

  virtual std::unique_ptr<Reader> reader() const
  {
    return std::make_unique<Reader>(*this);
  }

  //-----------------------------------------------------------------------
  /// This calculates the derivative of interpolate with respect to Line
  /// and Sample. First entry in results is derivative with respect to
  /// Line, the second is with respect to the Sample.
  //-----------------------------------------------------------------------

  std::array<double, 2> interpolate_derivative(double Line, double Sample) const
  {
    range_check_inclusive(Line, 0.0, static_cast<double>(number_line() - 1));
    range_check_inclusive(Sample, 0.0,
                          static_cast<double>(number_sample() - 1));
    // At the last centre, the derivative of the cell before it (one
    // sided, as at the first centre). An image of one line or sample
    // has no derivative across it.
    int i = std::min(static_cast<int>(Line), number_line() - 2);
    int j = std::min(static_cast<int>(Sample), number_sample() - 2);
    if(i < 0 || j < 0)
      throw Exception(
          "interpolate_derivative needs at least 2 lines and 2 samples");
    double t1 = unchecked_read_double(i, j);
    double t2 = unchecked_read_double(i, j + 1);
    double t3 = unchecked_read_double(i + 1, j);
    double t4 = unchecked_read_double(i + 1, j + 1);
    double t5 = t1 + (t2 - t1) * (Sample - j);
    double dt5 = t2 - t1;
    double t6 = t3 + (t4 - t3) * (Sample - j);
    double dt6 = t4 - t3;
    std::array<double, 2> res{};
    res[0] = t6 - t5;
    res[1] = dt5 + (dt6 - dt5) * (Line - i);
    return res;
  }

  virtual blitz::Array<double, 2> interpolate(double Line, double Sample,
                                              int Number_line,
                                              int Number_sample,
                                              double Fill_value = 0.0) const;

  //-----------------------------------------------------------------------
  /// This does a bilinear interpolation of the data for fractional
  /// Line and Sample.
  //-----------------------------------------------------------------------

  double interpolate(const ImageCoordinate& Ic) const
  {
    return interpolate(Ic.line, Ic.sample);
  }

  //-----------------------------------------------------------------------
  /// Some RasterImage may have overviews which are lower resolution
  /// images. If we do have these, then this will return the lower
  /// resolution RasterImage that has at least the given number of
  /// samples. If we don't have an overview, this returns a null - which
  /// the calling routine needs to be ready to handle.
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<RasterImage>
  overview(int UNUSED(Min_number_sample)) const
  {
    return std::shared_ptr<RasterImage>();
  }

  //-----------------------------------------------------------------------
  /// Return number of lines in the image.
  //-----------------------------------------------------------------------

  virtual int number_line() const = 0;

  //-----------------------------------------------------------------------
  /// Return number of samples in the image.
  //-----------------------------------------------------------------------

  virtual int number_sample() const = 0;

  //-----------------------------------------------------------------------
  /// Number of lines in the preferred tile size. Default is the entire
  /// image.
  //-----------------------------------------------------------------------

  virtual int number_tile_line() const { return number_line(); }

  //-----------------------------------------------------------------------
  /// Number of samples in the preferred tile size. Default is the entire
  /// image.
  //-----------------------------------------------------------------------

  virtual int number_tile_sample() const { return number_sample(); }

  //-----------------------------------------------------------------------
  /// Return pixel value at given line and sample, as an int (truncated;
  /// a value outside the range of int comes out wrong: use read_double,
  /// see copy_needs_double).
  //-----------------------------------------------------------------------

  int operator()(int Line, int Sample) const
  {
    range_check(Line, 0, number_line());
    range_check(Sample, 0, number_sample());
    return unchecked_read(Line, Sample);
  }

  //-----------------------------------------------------------------------
  /// Most of the time you should use the range checked operator(). But
  /// for some tight loops the range checking may be prohibitive. In
  /// those cases you can use this unchecked version.
  //-----------------------------------------------------------------------

  virtual int unchecked_read(int Line, int Sample) const = 0;
  virtual double unchecked_read_double(int Line, int Sample) const = 0;

  //-----------------------------------------------------------------------
  /// True if this image holds real values (not only integers): a
  /// floating point file or memory image, a calculated image
  /// (CalcRaster), or a wrapper of one. The default is false, for an
  /// image of integers.
  ///
  /// For such an image, read_double (the default one) reads
  /// unchecked_read_double rather than the int read, copy copies in
  /// double, and the in-memory copies (memory_raster_image_copy: in
  /// IgcMapProjected, IgcSimulated, AveragedImageGroundConnection and
  /// RpcImage) are MemoryRasterImageFloat, so the fractions are kept.
  /// A class whose values can have fractions must return true (or its
  /// input's, for a wrapper); raster_image_conformance_test checks
  /// every class with a Float32 source (Phase 11 decision D6).
  ///
  /// The int reads (read, operator(), read_ptr, read_into) always
  /// give int, truncated; values outside the range of int (a UInt32
  /// above 2^31 - 1, a large float) don't fit there and come out wrong
  /// with no error: use read_double for those.
  //-----------------------------------------------------------------------

  virtual bool copy_needs_double() const { return false; }

  //-----------------------------------------------------------------------
  /// Alternate name for operator(). Languages that wrap this class such
  /// as Ruby don't support operator(), so we give another name for the
  /// same function.
  //-----------------------------------------------------------------------

  int read(int Line, int Sample) const { return (*this)(Line, Sample); }

  //-----------------------------------------------------------------------
  /// Fill Res with the image starting at Lstart, Sstart; the size read
  /// is the extents of Res. Res can have any (non-negative) strides.
  ///
  /// This is what derived classes implement (it replaced the virtual
  /// read_ptr in GeoCal 2.0). They range check the region; the
  /// callers (read_ptr, read) also check the size first.
  //-----------------------------------------------------------------------

  virtual void read_into(int Lstart, int Sstart,
                         const RasterView& Res) const = 0;

  //-----------------------------------------------------------------------
  /// Return a subset of the image, into Res, which has room for
  /// Number_line * Number_sample values, one row after another.
  //-----------------------------------------------------------------------

  void read_ptr(int Lstart, int Sstart, int Number_line, int Number_sample,
                int* Res) const
  {
    // Check before making the mdspan: a negative extent violates its
    // constructor's precondition.
    check_read_size(Number_line, Number_sample);
    read_into(Lstart, Sstart,
              md::mdspan<int, md::dextents<std::ptrdiff_t, 2>>(Res, Number_line,
                                                               Number_sample));
  }
  //-----------------------------------------------------------------------
  /// Check the size passed to a read. A size of 0 is fine (the result
  /// is empty), a negative size is an error. Every read that makes an
  /// array of the size asked for calls this first, since an array
  /// with a negative size crashes.
  //-----------------------------------------------------------------------

  static void check_read_size(int Number_line, int Number_sample)
  {
    range_min_check(Number_line, 0);
    range_min_check(Number_sample, 0);
  }

  blitz::Array<int, 2> read(int Lstart, int Sstart, int Number_line,
                            int Number_sample) const;
  blitz::Array<int, 2> read_with_pad(int Lstart, int Sstart, int Number_line,
                                     int Number_sample,
                                     int Fill_value = 0) const;
  blitz::Array<int, 2> read(const RasterImageTileIterator& Ti) const;

  virtual blitz::Array<double, 2>
  read_double(int Lstart, int Sstart, int Number_line, int Number_sample) const;
  blitz::Array<double, 2> read_double_with_pad(int Lstart, int Sstart,
                                               int Number_line,
                                               int Number_sample,
                                               double Fill_value = 0.0) const;

  //-----------------------------------------------------------------------
  /// Write the pixel value to the given location.
  //-----------------------------------------------------------------------

  virtual void write(int Line, int Sample, int Val)
  {
    range_check(Line, 0, number_line());
    range_check(Sample, 0, number_sample());
    unchecked_write(Line, Sample, Val);
  }
  virtual void write(int Line, int Sample, double Val)
  {
    range_check(Line, 0, number_line());
    range_check(Sample, 0, number_sample());
    unchecked_write(Line, Sample, Val);
  }

  //-----------------------------------------------------------------------
  /// Most of the time you should use the range checked write. But
  /// for some tight loops the range checking may be prohibitive. In
  /// those cases you can use this unchecked version.
  //-----------------------------------------------------------------------

  virtual void unchecked_write(int Line, int Sample, int Val) = 0;
  virtual void unchecked_write(int Line, int Sample, double Val) = 0;

  //-----------------------------------------------------------------------
  /// Write V at Lstart, Sstart. V can have any (non-negative) strides.
  /// The default calls write for each pixel; derived classes can
  /// implement more efficient versions (they replaced the virtual
  /// write_ptr in GeoCal 2.0). A derived class that overrides one of
  /// the two should bring the other in with "using
  /// RasterImage::write_from;", or the override hides it.
  //-----------------------------------------------------------------------

  virtual void write_from(int Lstart, int Sstart, const ConstRasterView& V);
  virtual void write_from(int Lstart, int Sstart,
                          const ConstRasterViewDouble& V);

  //-----------------------------------------------------------------------
  /// Write a subset of the data, from V, which has Number_line *
  /// Number_sample values, one row after another.
  //-----------------------------------------------------------------------

  void write_ptr(int Lstart, int Sstart, int Number_line, int Number_sample,
                 const int* V)
  {
    check_read_size(Number_line, Number_sample);
    write_from(Lstart, Sstart,
               md::mdspan<const int, md::dextents<std::ptrdiff_t, 2>>(
                   V, Number_line, Number_sample));
  }
  void write_ptr(int Lstart, int Sstart, int Number_line, int Number_sample,
                 const double* V)
  {
    check_read_size(Number_line, Number_sample);
    write_from(Lstart, Sstart,
               md::mdspan<const double, md::dextents<std::ptrdiff_t, 2>>(
                   V, Number_line, Number_sample));
  }

  virtual void write(int Lstart, int Sstart, const blitz::Array<int, 2>& A);
  virtual void write(int Lstart, int Sstart, const blitz::Array<double, 2>& A);

  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------

  virtual void print(std::ostream& Os) const
  {
    Os << "Raster image " << number_line() << " x " << number_sample() << "\n";
  }

  /// *********************************************************************
  /// Functions available if we have MapInfo data.
  /// *********************************************************************

  //-----------------------------------------------------------------------
  /// Indicate if we have MapInfo. The default is false, but derived
  /// classes can override this.
  //-----------------------------------------------------------------------

  virtual bool has_map_info() const { return false; }

  ///-----------------------------------------------------------------------
  /// MapInfo for image.
  //-----------------------------------------------------------------------

  virtual const MapInfo& map_info() const
  {
    throw Exception("Do not have MapInfo for this RasterImage");
  }

  //-----------------------------------------------------------------------
  /// Shortcut to calling mapinfo().ground_coordinate.
  //-----------------------------------------------------------------------

  std::shared_ptr<GroundCoordinate>
  ground_coordinate(const ImageCoordinate& Ic) const
  {
    return map_info().ground_coordinate(Ic.sample, Ic.line);
  }

  //-----------------------------------------------------------------------
  /// Shortcut to calling mapinfo().ground_coordinate.
  //-----------------------------------------------------------------------

  std::shared_ptr<GroundCoordinate> ground_coordinate(const ImageCoordinate& Ic,
                                                      const Dem& D) const
  {
    return map_info().ground_coordinate(Ic.sample, Ic.line, D);
  }

  //-----------------------------------------------------------------------
  /// Shortcut to calling mapinfo().ground_coordinate.
  //-----------------------------------------------------------------------

  std::shared_ptr<GroundCoordinate> ground_coordinate(double Line,
                                                      double Sample) const
  {
    return map_info().ground_coordinate(Sample, Line);
  }

  //-----------------------------------------------------------------------
  /// Shortcut to calling mapinfo().ground_coordinate.
  //-----------------------------------------------------------------------

  std::shared_ptr<GroundCoordinate>
  ground_coordinate(double Line, double Sample, const Dem& D) const
  {
    return map_info().ground_coordinate(Sample, Line, D);
  }

  //-----------------------------------------------------------------------
  /// Shortcut to calling mapinfo().coordinate.
  //-----------------------------------------------------------------------

  ImageCoordinate coordinate(const GroundCoordinate& Gc) const
  {
    ImageCoordinate ic;
    map_info().coordinate(Gc, ic.sample, ic.line);
    return ic;
  }
  ImageCoordinate coordinate(const Geodetic& Gc) const
  {
    ImageCoordinate ic;
    map_info().coordinate(Gc, ic.sample, ic.line);
    return ic;
  }
  blitz::Array<double, 2> coordinate(const blitz::Array<double, 1>& Lat,
                                     const blitz::Array<double, 1>& Lon) const;

  double grid_center_line_resolution() const;
  double grid_center_sample_resolution() const;

  /// *********************************************************************
  /// Functions available if we have RPC
  /// *********************************************************************

  //-----------------------------------------------------------------------
  /// Indicate if we have Rpc. The default is false, but derived
  /// classes can override this.
  //-----------------------------------------------------------------------

  virtual bool has_rpc() const { return false; }

  ///-----------------------------------------------------------------------
  /// Rpc for image.
  //-----------------------------------------------------------------------

  virtual Rpc rpc() const
  {
    throw Exception("Do not have RPC for this RasterImage");
  }

  ///-----------------------------------------------------------------------
  /// Pointer version of rpc(). This makes python happier.
  ///-----------------------------------------------------------------------

  std::shared_ptr<Rpc> rpc_ptr() const { return std::make_shared<Rpc>(rpc()); }

  /// *********************************************************************
  /// Functions available if we have RSM
  /// *********************************************************************

  //-----------------------------------------------------------------------
  /// Indicate if we have Rsm. The default is false, but derived
  /// classes can override this.
  //-----------------------------------------------------------------------

  virtual bool has_rsm() const { return false; }

  ///-----------------------------------------------------------------------
  /// Rsm for image.
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<Rsm> rsm() const
  {
    throw Exception("Do not have RSM for this RasterImage");
  }
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a array of Raster Image. This isn't much more than a 
  std::vector, but we do have added support in python of being able to
  serialize this.
*******************************************************************/

class ArrayRasterImage : public Printable<ArrayRasterImage> {
public:
  //-----------------------------------------------------------------------
  /// Create an empty array.
  //-----------------------------------------------------------------------

  ArrayRasterImage() = default;

  //-----------------------------------------------------------------------
  /// Add to the array.
  //-----------------------------------------------------------------------
  void push_back(const std::shared_ptr<RasterImage>& Img)
  {
    img_.push_back(Img);
  }

  //-----------------------------------------------------------------------
  /// Return size
  //-----------------------------------------------------------------------
  int size() const { return static_cast<int>(img_.size()); }

  //-----------------------------------------------------------------------
  /// Return value at given index
  //-----------------------------------------------------------------------
  const std::shared_ptr<RasterImage>& operator()(int I) const
  {
    range_check(I, 0, size());
    return img_[static_cast<std::size_t>(I)];
  }

  std::shared_ptr<RasterImage>& operator()(int I)
  {
    range_check(I, 0, size());
    return img_[static_cast<std::size_t>(I)];
  }

  void print(std::ostream& Os) const
  {
    Os << "ArrayRasterImage of " << size() << " images";
  }
private:
  std::vector<std::shared_ptr<RasterImage>> img_;
  GEOCAL_SERIALIZABLE();
};

void copy(const RasterImage& Img_in, RasterImage& Img_out,
          bool diagnostic = false, int Tile_nline = -1, int Tile_nsamp = -1);
void copy_no_fill(const RasterImage& Img_in, RasterImage& Img_out,
                  int Fill_value = 0, bool diagnostic = false);
void copy_only_to_fill(const RasterImage& Img_in, RasterImage& Img_out,
                       int Fill_value = 0, bool diagnostic = false);
void fill_image(RasterImage& Img, int Fill_value = 0, bool diagnostic = false,
                int Tile_nline = -1, int Tile_nsamp = -1);

/// Loop through all data, going by tiles.

// IND1 and IND2 are the names of the loop variables, so they can't be in
// parentheses.
// NOLINTBEGIN(bugprone-macro-parentheses)
#define RASTER_FOREACH(IMG, IND1, IND2)                                        \
  for(int i1 = 0; i1 < (IMG).number_line(); i1 += (IMG).number_tile_line())    \
    for(int j1 = 0; j1 < (IMG).number_sample();                                \
        j1 += (IMG).number_tile_sample())                                      \
      for(int IND1 = i1;                                                       \
          IND1 < i1 + (IMG).number_tile_line() && IND1 < (IMG).number_line();  \
          ++IND1)                                                              \
        for(int IND2 = j1; IND2 < j1 + (IMG).number_tile_sample() &&           \
                           IND2 < (IMG).number_sample();                       \
            ++IND2)
// NOLINTEND(bugprone-macro-parentheses)

/****************************************************************/ /**
  It can be useful to step through a Raster Image in tiles. This is
  a helper class for RasterImage to do this.
*******************************************************************/

class RasterImageTileIterator : public Printable<RasterImageTileIterator> {
public:
  explicit RasterImageTileIterator(const RasterImage& Ri);
  RasterImageTileIterator(const RasterImage& Ri, int Number_tile_line,
                          int Number_tile_sample);
  int istart() const { return istart_; }
  int jstart() const { return jstart_; }
  int iend() const { return iend_; }
  int jend() const { return jend_; }
  int number_line() const { return iend_ - istart_; }
  int number_sample() const { return jend_ - jstart_; }
  bool end() const { return istart() >= ri.number_line(); }
  RasterImageTileIterator& operator++();
  void print(std::ostream& Os) const
  {
    Os << "RasterImageTileIterator (" << istart() << ", " << jstart() << ") - ("
       << iend() << ", " << jend() << ")";
  }
private:
  // The shared_ptr that owns ri, if one does: the iterator keeps its
  // image alive (Phase 10 finding 2: from python the image could be a
  // temporary).
  std::shared_ptr<const GenericObject> owner;
  const RasterImage& ri;
  int istart_, jstart_, iend_, jend_, ntl, nts;
};

}

GEOCAL_EXPORT_KEY(ArrayRasterImage);
GEOCAL_EXPORT_KEY(RasterImage);
