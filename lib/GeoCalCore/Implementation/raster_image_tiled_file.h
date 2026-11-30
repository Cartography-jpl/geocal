#pragma once
#include "tiled_file.h"
#include <memory>
#include "raster_image_variable.h"

namespace GeoCal {
/****************************************************************/ /**
  This is a RasterImage that is implemented as a TiledFile<T, 2>.
*******************************************************************/

class RasterImageTiledFile : public RasterImageVariable {
public:
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    RasterImageVariable::thread_safety_members(Res);
    thread_safety_add(Res, data_);
  }

  using index = TiledFileBase<2>::index;

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit RasterImageTiledFile(const std::shared_ptr<TiledFileBase<2>>& D)
  {
    initialize(D);
  }

  RasterImageTiledFile(const std::shared_ptr<TiledFileBase<2>>& D,
                       const MapInfo& M)
  {
    initialize(D, M);
  }

  //-----------------------------------------------------------------------
  /// Underlying data.
  //-----------------------------------------------------------------------

  const TiledFileBase<2>& tile_file_base() const { return *data_; }

  //-----------------------------------------------------------------------
  /// Underlying data.
  //-----------------------------------------------------------------------

  TiledFileBase<2>& tile_file_base() { return *data_; }

  //-----------------------------------------------------------------------
  /// Underlying data.
  //-----------------------------------------------------------------------

  const std::shared_ptr<TiledFileBase<2>>& tile_file_base_ptr() const
  {
    return data_;
  }

  //-----------------------------------------------------------------------
  /// Return pixel value at given line and sample.
  //-----------------------------------------------------------------------

  int unchecked_read(int Line, int Sample) const override
  {
    std::array<index, 2> i = {{Line, Sample}};
    return data_->get_int(i);
  }

  //-----------------------------------------------------------------------
  /// Return pixel value at given line and sample.
  //-----------------------------------------------------------------------

  double unchecked_read_double(int Line, int Sample) const override
  {
    std::array<index, 2> i = {{Line, Sample}};
    return data_->get_double(i);
  }

  //-----------------------------------------------------------------------
  /// A Reader for the calling thread, reading through the file's own
  /// (TiledFileBase::reader): with shared tiles, the thread's tiles are
  /// found once. It reads the file, not unchecked_read_double: a
  /// subclass that overrides unchecked_read_double (to scale the
  /// values, say) must override reader too (returning a plain
  /// RasterImage::Reader is enough).
  //-----------------------------------------------------------------------

  std::unique_ptr<RasterImage::Reader> reader() const override
  {
    return std::make_unique<TiledReader>(*this, data_->reader());
  }

  //-----------------------------------------------------------------------
  /// Number of tiles
  //-----------------------------------------------------------------------

  int number_tile() const { return static_cast<int>(data_->number_tile()); }

  //-----------------------------------------------------------------------
  /// Return a subset of the image.
  //-----------------------------------------------------------------------

  void read_into(int Lstart, int Sstart, const RasterView& Res) const override
  {
    // TiledFile needs at least one line and sample; an empty region
    // reads nothing (it threw before GeoCal 2.0).
    if(Res.extent(0) == 0 || Res.extent(1) == 0)
      return;
    std::array<index, 2> min_index = {{Lstart, Sstart}};
    std::array<index, 2> max_index = {
        {Lstart + static_cast<index>(Res.extent(0)),
         Sstart + static_cast<index>(Res.extent(1))}};
    // TiledFile reads into a contiguous buffer (the file libraries
    // underneath do), so a strided Res goes through a temporary.
    read_contiguous(
        Res, [&](int* Buf) { data_->read_int(min_index, max_index, Buf); });
  }

  blitz::Array<double, 2> read_double(int Lstart, int Sstart, int Number_line,
                                      int Number_sample) const override
  {
    RasterImage::check_read_size(Number_line, Number_sample);
    std::array<index, 2> min_index = {{Lstart, Sstart}};
    std::array<index, 2> max_index = {
        {Lstart + Number_line, Sstart + Number_sample}};
    blitz::Array<double, 2> res(Number_line, Number_sample);
    if(Number_line > 0 && Number_sample > 0)
      data_->read_double(min_index, max_index, res.data());
    return res;
  }

  //-----------------------------------------------------------------------
  /// Write the pixel value to the given location.
  //-----------------------------------------------------------------------

  void unchecked_write(int Line, int Sample, int Val) override
  {
    std::array<index, 2> i = {{Line, Sample}};
    data_->write_int(i, Val);
  }

  void unchecked_write(int Line, int Sample, double Val) override
  {
    std::array<index, 2> i = {{Line, Sample}};
    data_->write_double(i, Val);
  }

  //-----------------------------------------------------------------------
  /// Write a subset of the image.
  //-----------------------------------------------------------------------

  void write_from(int Lstart, int Sstart, const ConstRasterView& V) override
  {
    if(V.extent(0) == 0 || V.extent(1) == 0)
      return;
    std::array<index, 2> min_index = {{Lstart, Sstart}};
    std::array<index, 2> max_index = {
        {Lstart + static_cast<index>(V.extent(0)),
         Sstart + static_cast<index>(V.extent(1))}};
    write_contiguous(V, [&](const int* Buf) {
      data_->write_int_arr(min_index, max_index, Buf);
    });
  }

  void write_from(int Lstart, int Sstart,
                  const ConstRasterViewDouble& V) override
  {
    if(V.extent(0) == 0 || V.extent(1) == 0)
      return;
    std::array<index, 2> min_index = {{Lstart, Sstart}};
    std::array<index, 2> max_index = {
        {Lstart + static_cast<index>(V.extent(0)),
         Sstart + static_cast<index>(V.extent(1))}};
    write_contiguous(V, [&](const double* Buf) {
      data_->write_double_arr(min_index, max_index, Buf);
    });
  }

  //-----------------------------------------------------------------------
  /// Flush data to disk
  //-----------------------------------------------------------------------

  virtual void flush() const { data_->flush(); }

  //-----------------------------------------------------------------------
  /// True for a file of real values (a float or double TiledFile).
  //-----------------------------------------------------------------------

  bool copy_needs_double() const override
  {
    return data_ && data_->holds_real_values();
  }

  //-----------------------------------------------------------------------
  /// Number of times we have swapped a tile since reset_number_swap called.
  //-----------------------------------------------------------------------

  unsigned int number_swap() const { return data_->number_swap(); }

  //-----------------------------------------------------------------------
  /// Reset number of swap counter to 0.
  //-----------------------------------------------------------------------

  void reset_number_swap() { data_->reset_number_swap(); }

protected:
  //-----------------------------------------------------------------------
  /// Default constructor. Derived classes should call initialize before
  /// finishing their constructor.
  //-----------------------------------------------------------------------

  RasterImageTiledFile() = default;

  //-----------------------------------------------------------------------
  /// Initialize class.
  //-----------------------------------------------------------------------

  void initialize(const std::shared_ptr<TiledFileBase<2>>& D)
  {
    data_ = D;
    number_line_ = static_cast<int>(D->size()[0]);
    number_sample_ = static_cast<int>(D->size()[1]);
    number_tile_line_ = static_cast<int>(data_->tile_size()[0]);
    number_tile_sample_ = static_cast<int>(data_->tile_size()[1]);
  }
  void initialize(const std::shared_ptr<TiledFileBase<2>>& D, const MapInfo& M)
  {
    initialize(D);
    map_info_ = std::make_shared<MapInfo>(M);
  }

  std::shared_ptr<TiledFileBase<2>> data_; ///< Underlying data.
private:
  class TiledReader final : public RasterImage::Reader {
  public:
    TiledReader(const RasterImage& Img,
                std::unique_ptr<TiledFileBase<2>::Reader>&& R)
      : RasterImage::Reader(Img), r_(std::move(R))
    {
    }
    double unchecked_read_double(int Line, int Sample) const override
    {
      return r_->get_double(std::array<index, 2>{{Line, Sample}});
    }
    double unchecked_interpolate(double Line, double Sample) const override
    {
      return r_->interpolate(Line, Sample);
    }
  private:
    std::unique_ptr<TiledFileBase<2>::Reader> r_;
  };
  GEOCAL_SERIALIZABLE_SPLIT();
};

}

GEOCAL_EXPORT_KEY(RasterImageTiledFile);
