#pragma once
#include "tiled_file.h"
#include "archive_path.h"
#include "raster_image_tiled_file.h"
#include <mutex>

namespace MSPI::Shared {
class L1B1Reader; // Forward declaration.
}

namespace GeoCal {
/****************************************************************/ /**
  This provides access to a AirMspiL1b1File. 

  Note that somewhat confusingly, row index is *not* the same as the
  MspiCamera band index. In fact, for the current configuration the
  MspiCamera bands run in the *opposite* order from the row index. 
  You should not assume any particular relationship between the 2,
  instead you'll want to relate the *row numbers* to each other, which
  are consistent. AirMspiIgc handles this correctly, but if you are
  directly working with these classes you'll need to do that yourself.

  Thread safety: not thread safe, because reading tiles isn't (see
  TiledFile). The row numbers are read once (std::call_once), the first
  time they're needed, so they are safe to use from several threads.
*******************************************************************/
class AirMspiL1b1File : public TiledFile<float, 2> {
public:
  explicit AirMspiL1b1File(const std::string& Fname,
                           const std::string& Swath_to_use = "660-I",
                           int Min_l1b1_line = 0, int Max_l1b1_line = -1,
                           int Tile_number_line = -1,
                           int Tile_number_sample = -1,
                           unsigned int Number_tile = 4);

  //-----------------------------------------------------------------------
  /// Number of row index. Note that a lot of the MSPI shared stuff is
  /// written using "row_number", which is an underlying CCD row I
  /// think. Row_index is just an index into the available rows.
  //-----------------------------------------------------------------------

  int number_row_index() const
  {
    fill_in_row_number();
    return static_cast<int>(row_number_.size());
  }

  std::vector<std::string> field_names(int Row_index) const;
  float wavelength(int Row_index) const;
  float polarization_angle(int Row_index) const;
  std::string swath_name(int Row_index) const;
  std::string granule_id() const;
  std::vector<Time> time() const;

  //-----------------------------------------------------------------------
  /// Swath we are using to read data from.
  //-----------------------------------------------------------------------

  std::string swath_to_use() const { return swath_name(row_index_to_use_); }

  std::string field_name(int Row_index) const;

  //-----------------------------------------------------------------------
  /// The field of the row we use that the data is read from (see
  /// field_name).
  //-----------------------------------------------------------------------

  std::string field_to_use() const { return field_name(row_index_to_use_); }

  //-----------------------------------------------------------------------
  /// Row index to use. Setting it changes the row the data and time()
  /// come from, and the file's size() to that row's number of frames
  /// (from Min_l1b1_line, at most to Max_l1b1_line). A RasterImage
  /// made from this file before keeps its old size: make a new one (as
  /// AirMspiIgc::band does).
  //-----------------------------------------------------------------------

  int row_index_to_use() const { return row_index_to_use_; }

  //-----------------------------------------------------------------------
  /// Row number to use.
  //-----------------------------------------------------------------------

  int row_number_to_use() const
  {
    return row_index_to_row_number(row_index_to_use_);
  }

  void row_index_to_use(int Row_index);

  int row_index_to_row_number(int Row_index) const;
  int row_number_to_row_index(int Row_number) const;

  //-----------------------------------------------------------------------
  /// The file name we are using.
  //-----------------------------------------------------------------------

  const std::string& file_name() const { return fname.written(); }

  //-----------------------------------------------------------------------
  /// The absolute path of the file (see ArchivePath).
  //-----------------------------------------------------------------------

  const std::string& resolved_file_name() const { return fname.resolved(); }
protected:
  using index = TiledFile<float, 2>::index;
  void read_tile(const std::array<index, 2>& Min_index,
                 const std::array<index, 2>& Max_index,
                 float* Res) const override;
  void write_tile([[maybe_unused]] const std::array<index, 2>& Min_index,
                  [[maybe_unused]] const std::array<index, 2>& Max_index,
                  [[maybe_unused]] const float* V) const override
  {
    throw Exception("AirMspiL1b1File is read only, can't write");
  }
private:
  int row_index_to_use_{};
  // Read once, by fill_in_row_number.
  mutable std::vector<int> row_number_;
  mutable std::once_flag row_number_once_;
  void fill_in_row_number() const;
  ArchivePath fname;
  int min_l1b1_line{};
  // -1 means the last frame of the row
  int max_l1b1_line{-1};
  void set_size(int Tile_number_line, int Tile_number_sample,
                unsigned int Number_tile);
  std::shared_ptr<MSPI::Shared::L1B1Reader> l1b1_reader() const;
  AirMspiL1b1File() = default;
  GEOCAL_SERIALIZABLE_SPLIT();
};

class AirMspiL1b1 : public RasterImageTiledFile {
public:
  explicit AirMspiL1b1(const std::string& Fname,
                       const std::string& Swath_to_use = "660-I",
                       int Tile_number_line = -1, int Tile_number_sample = -1,
                       unsigned int Number_tile = 4);
  explicit AirMspiL1b1(const std::shared_ptr<AirMspiL1b1File>& L1b1_file,
                       int Tile_number_line = -1, int Tile_number_sample = -1,
                       unsigned int Number_tile = 4);

  //-----------------------------------------------------------------------
  /// Underlying L1b1File.
  //-----------------------------------------------------------------------

  const std::shared_ptr<AirMspiL1b1File>& l1b1_file() const
  {
    return l1b1_file_;
  }
private:
  std::shared_ptr<AirMspiL1b1File> l1b1_file_;
  AirMspiL1b1() = default;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(AirMspiL1b1File);
GEOCAL_CLASS_VERSION(AirMspiL1b1File, 1);
GEOCAL_EXPORT_KEY(AirMspiL1b1);
