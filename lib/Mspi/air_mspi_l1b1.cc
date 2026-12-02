#include "geocal_build_config.h"
#include "air_mspi_l1b1.h"
#include <algorithm>
#include "geocal_serialize_support.h"
#include "air_mspi_file.h"
#ifdef HAVE_MSPI_SHARED
#include "MSPI-Shared/File/L1B1File/src/l1b1_reader.h"
#include <utility>
#endif

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void AirMspiL1b1File::save(Archive& ar,
                           [[maybe_unused]] const unsigned int version) const
{
  // The name to write for this archive (ArchivePath::save_name).
  std::string fname_save = fname.save_name();
  ar& GEOCAL_BASE_OBJECT_NVP(TiledFile_float_2) & GEOCAL_NVP(min_l1b1_line) &
      GEOCAL_NVP2("fname", fname_save) & GEOCAL_NVP_(row_index_to_use);
  ar& GEOCAL_NVP(max_l1b1_line);
}

template<class Archive>
void AirMspiL1b1File::load(Archive& ar,
                           [[maybe_unused]] const unsigned int version)
{
  std::string fname_read;
  ar& GEOCAL_BASE_OBJECT_NVP(TiledFile_float_2) & GEOCAL_NVP(min_l1b1_line) &
      GEOCAL_NVP2("fname", fname_read) & GEOCAL_NVP_(row_index_to_use);
  if(version > 0)
    ar& GEOCAL_NVP(max_l1b1_line);
  else
    // Version 0 didn't save it: keep the number of lines the object had
    max_l1b1_line = min_l1b1_line + static_cast<int>(size()[0]) - 1;
  // Relative to the archive's directory (ArchivePath). The reader is
  // opened later, on demand, with this path.
  fname = ArchivePath(fname_read, true);
}

template<class Archive>
void AirMspiL1b1::serialize(Archive& ar,
                            [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(RasterImageTiledFile) & GEOCAL_NVP_(l1b1_file);
}

GEOCAL_IMPLEMENT(AirMspiL1b1);
GEOCAL_SPLIT_IMPLEMENT(AirMspiL1b1File);
#endif

//-----------------------------------------------------------------------
/// Open file for reading. We do this on demand, because there is a
/// limit to the number of HDF swaths that can be opened at one time,
/// which is easily exceeded by opening just a few sequences.
//-----------------------------------------------------------------------

std::shared_ptr<MSPI::Shared::L1B1Reader> AirMspiL1b1File::l1b1_reader() const
{
#ifdef HAVE_MSPI_SHARED
  return std::make_shared<MSPI::Shared::L1B1Reader>(fname.resolved());
#else
  throw Exception("This class requires that MSPI Shared library be available");
#endif
}

//-----------------------------------------------------------------------
/// Constructor.
//-----------------------------------------------------------------------

AirMspiL1b1File::AirMspiL1b1File(
    const std::string& Fname, [[maybe_unused]] const std::string& Swath_to_use,
    int Min_l1b1_line, [[maybe_unused]] int Max_l1b1_line,
    [[maybe_unused]] int Tile_number_line,
    [[maybe_unused]] int Tile_number_sample,
    [[maybe_unused]] unsigned int Number_tile)
  : fname(Fname, true), min_l1b1_line(Min_l1b1_line),
    max_l1b1_line(Max_l1b1_line)
{
#ifdef HAVE_MSPI_SHARED
  row_index_to_use_ = -1;
  for(int i = 0; i < number_row_index(); ++i)
    if(swath_name(i) == Swath_to_use)
      row_index_to_use_ = i;
  if(row_index_to_use_ < 0) {
    Exception e;
    e << "Could not find swath " << Swath_to_use << " in file "
      << fname.description();
    throw e;
  }
  set_size(Tile_number_line, Tile_number_sample, Number_tile);
#else
  throw Exception("This class requires that MSPI Shared library be available");
#endif
}

//-----------------------------------------------------------------------
/// Set the file size from the number of frames of the row we use. A
/// tile size < 0 is the whole file in that direction.
//-----------------------------------------------------------------------

void AirMspiL1b1File::set_size([[maybe_unused]] int Tile_number_line,
                               [[maybe_unused]] int Tile_number_sample,
                               [[maybe_unused]] unsigned int Number_tile)
{
#ifdef HAVE_MSPI_SHARED
  std::shared_ptr<MSPI::Shared::L1B1Reader> l1read = l1b1_reader();
  using tindex = TiledFile<float, 2>::index;
  std::array<tindex, 2> file_size{};
  std::array<tindex, 2> tile_size{};
  file_size[0] =
      static_cast<tindex>(l1read->number_frame(row_number_to_use())) -
      min_l1b1_line;
  if(max_l1b1_line > -1 && file_size[0] > max_l1b1_line - min_l1b1_line + 1)
    file_size[0] = max_l1b1_line - min_l1b1_line + 1;
  file_size[1] = static_cast<tindex>(l1read->number_pixel());
  if(Tile_number_line < 0)
    tile_size[0] = file_size[0];
  else
    tile_size[0] = Tile_number_line;
  if(Tile_number_sample < 0)
    tile_size[1] = file_size[1];
  else
    tile_size[1] = Tile_number_sample;
  initialize(file_size, tile_size, Number_tile);
#else
  throw Exception("This class requires that MSPI Shared library be available");
#endif
}

//-----------------------------------------------------------------------
/// Change the row we use, see the header.
//-----------------------------------------------------------------------

void AirMspiL1b1File::row_index_to_use(int Row_index)
{
  range_check(Row_index, 0, number_row_index());
  flush();
  clear_tile();
  // A tile that was the whole file in a direction stays so
  int tile_line =
      (tile_size()[0] >= size()[0] ? -1 : static_cast<int>(tile_size()[0]));
  int tile_sample =
      (tile_size()[1] >= size()[1] ? -1 : static_cast<int>(tile_size()[1]));
  unsigned int ntile = TiledFileBase<2>::number_tile();
  int old_row = row_index_to_use_;
  row_index_to_use_ = Row_index;
  try {
    set_size(tile_line, tile_sample, ntile);
  } catch(...) {
    row_index_to_use_ = old_row;
    throw;
  }
}

//-----------------------------------------------------------------------
/// Map Row index to row number.
//-----------------------------------------------------------------------

int AirMspiL1b1File::row_index_to_row_number(int Row_index) const
{
  fill_in_row_number();
  range_check(Row_index, 0, static_cast<int>(row_number_.size()));
  return row_number_[static_cast<std::size_t>(Row_index)];
}

//-----------------------------------------------------------------------
/// Map row number to row index.
//-----------------------------------------------------------------------

int AirMspiL1b1File::row_number_to_row_index(int Row_number) const
{
  fill_in_row_number();
  std::vector<int>::const_iterator f =
      std::ranges::find(row_number_, Row_number);
  if(f == row_number_.end()) {
    Exception e("Row number not assigned to row index: ");
    e << Row_number;
    throw e;
  }
  return static_cast<int>(f - row_number_.begin());
}

void AirMspiL1b1File::fill_in_row_number() const
{
  // If this throws, the next call tries again.
#ifdef HAVE_MSPI_SHARED
  std::call_once(row_number_once_,
                 [this] { row_number_ = l1b1_reader()->row_numbers(); });
#else
  throw Exception("This class requires that MSPI Shared library be available");
#endif
}

//-----------------------------------------------------------------------
/// Return the field names for the given row_index.
//-----------------------------------------------------------------------

std::vector<std::string>
AirMspiL1b1File::field_names([[maybe_unused]] int Row_index) const
{
#ifdef HAVE_MSPI_SHARED
  return l1b1_reader()->field_names(row_index_to_row_number(Row_index));
#else
  throw Exception("This class requires that MSPI Shared library be available");
#endif
}

//-----------------------------------------------------------------------
/// The field a row's data is read from: the one the swath name ends
/// with ("I" for "660-I", "Q" for "865-Q", "U" for "865-U"), or "I" if
/// the row has no such field. A row with neither raises. (Before P16
/// S52 the data was always read from "I", which the Q and U rows don't
/// have, so they couldn't be read.)
//-----------------------------------------------------------------------

std::string AirMspiL1b1File::field_name(int Row_index) const
{
  std::vector<std::string> fields = field_names(Row_index);
  std::string swath = swath_name(Row_index);
  std::string::size_type p = swath.rfind('-');
  if(p != std::string::npos) {
    std::string f = swath.substr(p + 1);
    if(std::ranges::find(fields, f) != fields.end())
      return f;
  }
  if(std::ranges::find(fields, "I") != fields.end())
    return "I";
  Exception e;
  e << "Row index " << Row_index << " (swath " << swath
    << ") has no field named by its swath and no \"I\" field in file "
    << fname.description();
  throw e;
}

//-----------------------------------------------------------------------
/// Return the granule id.
//-----------------------------------------------------------------------

std::string AirMspiL1b1File::granule_id() const
{
#ifdef HAVE_MSPI_SHARED
  return l1b1_reader()->granule_id();
#else
  throw Exception("This class requires that MSPI Shared library be available");
#endif
}

void AirMspiL1b1File::read_tile(
    [[maybe_unused]] const std::array<index, 2>& Min_index,
    [[maybe_unused]] const std::array<index, 2>& Max_index,
    [[maybe_unused]] float* Res) const
{
#ifdef HAVE_MSPI_SHARED
  boost::multi_array<float, 2> d =
      l1b1_reader()->read_data(row_number_to_use(), field_to_use(),
                               static_cast<int>(Min_index[0] + min_l1b1_line),
                               static_cast<int>(Max_index[0] - Min_index[0]));
  for(boost::multi_array<float, 2>::index i = 0;
      i < static_cast<boost::multi_array<float, 2>::index>(d.shape()[0]); ++i)
    for(auto j = Min_index[1]; j < Max_index[1]; ++j, ++Res)
      *Res = d[i][j];
#else
  throw Exception("This class requires that MSPI Shared library be available");
#endif
}

//-----------------------------------------------------------------------
/// Return the time for each line.
//-----------------------------------------------------------------------

std::vector<Time> AirMspiL1b1File::time() const
{
#ifdef HAVE_MSPI_SHARED
  std::shared_ptr<MSPI::Shared::L1B1Reader> l1read = l1b1_reader();
  Time tepoch = Time::parse_time(l1read->epoch());
  std::vector<double> toffset = l1read->read_time(
      row_number_to_use(), min_l1b1_line, static_cast<int>(size()[0]));
  std::vector<Time> tlist;
  tlist.reserve(toffset.size());
  for(double toff : toffset)
    tlist.push_back(tepoch + toff);
  return tlist;
#else
  throw Exception("This class requires that MSPI Shared library be available");
#endif
}

//-----------------------------------------------------------------------
/// Return the wavelength for the given row_index.
//-----------------------------------------------------------------------

float AirMspiL1b1File::wavelength([[maybe_unused]] int Row_index) const
{
#ifdef HAVE_MSPI_SHARED
  return l1b1_reader()->wavelength(row_index_to_row_number(Row_index));
#else
  throw Exception("This class requires that MSPI Shared library be available");
#endif
}

//-----------------------------------------------------------------------
/// Return the polarization angle for the given row_index.
//-----------------------------------------------------------------------

float AirMspiL1b1File::polarization_angle([[maybe_unused]] int Row_index) const
{
#ifdef HAVE_MSPI_SHARED
  return l1b1_reader()->polarization_angle(row_index_to_row_number(Row_index));
#else
  throw Exception("This class requires that MSPI Shared library be available");
#endif
}

//-----------------------------------------------------------------------
/// Return the swath name for the given row_index.
//-----------------------------------------------------------------------

std::string AirMspiL1b1File::swath_name([[maybe_unused]] int Row_index) const
{
#ifdef HAVE_MSPI_SHARED
  return l1b1_reader()->swath_name(row_index_to_row_number(Row_index));
#else
  throw Exception("This class requires that MSPI Shared library be available");
#endif
}

//-----------------------------------------------------------------------
/// Constructor.
//-----------------------------------------------------------------------

AirMspiL1b1::AirMspiL1b1(const std::string& Fname,
                         const std::string& Swath_to_use, int Tile_number_line,
                         int Tile_number_sample, unsigned int Number_tile)
  : l1b1_file_(new AirMspiL1b1File(Fname, Swath_to_use, 0, -1, Tile_number_line,
                                   Tile_number_sample, Number_tile))
{
  initialize(l1b1_file_);
}

//-----------------------------------------------------------------------
/// Constructor.
//-----------------------------------------------------------------------

AirMspiL1b1::AirMspiL1b1(const std::shared_ptr<AirMspiL1b1File>& L1b1_file,
                         [[maybe_unused]] int Tile_number_line,
                         [[maybe_unused]] int Tile_number_sample,
                         [[maybe_unused]] unsigned int Number_tile)
  : l1b1_file_(L1b1_file)
{
  initialize(l1b1_file_);
}
