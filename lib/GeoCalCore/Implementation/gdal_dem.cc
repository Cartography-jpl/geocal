#include "gdal_dem.h"
#include "geocal_serialize_support.h"

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void GdalDem::save(Archive& ar,
                   [[maybe_unused]] const unsigned int version) const
{
  unsigned int ntile = number_tile();
  int tile_number_line = number_line_per_tile();
  int tile_number_sample = number_sample_per_tile();
  // The name to write for this archive (ArchivePath::save_name).
  std::string fname_save = fname.save_name();
  ar& GEOCAL_BASE_OBJECT_NVP(DemMapInfo) & GEOCAL_NVP2("fname", fname_save) &
      GEOCAL_NVP_(band_id) & GEOCAL_NVP2("number_tile", ntile) &
      GEOCAL_NVP(tile_number_line) & GEOCAL_NVP(tile_number_sample) &
      GEOCAL_NVP_(height_scale_argument);
}

template<class Archive>
void GdalDem::load(Archive& ar, const unsigned int version)
{
  unsigned int ntile;
  int tile_number_line;
  int tile_number_sample;
  std::string fname_read;
  ar& GEOCAL_BASE_OBJECT_NVP(DemMapInfo) & GEOCAL_NVP2("fname", fname_read) &
      GEOCAL_NVP_(band_id) & GEOCAL_NVP2("number_tile", ntile) &
      GEOCAL_NVP(tile_number_line) & GEOCAL_NVP(tile_number_sample);
  // Version 0 (before bug hunt finding 177) had no Height_scale argument.
  height_scale_argument_.reset();
  if(version > 0)
    ar& GEOCAL_NVP_(height_scale_argument);
  // Relative to the archive's directory, not the current one.
  initialize(ArchivePath(fname_read), datum_, band_id_, outside_dem_is_error_,
             static_cast<int>(ntile), tile_number_line, tile_number_sample);
}

GEOCAL_SPLIT_IMPLEMENT(GdalDem);
#endif

//-----------------------------------------------------------------------
/// Constructor that reads an existing file to get the Dem data. The
/// default Datum used if none is supplied is DidDatum, which is relative
/// to WGS-84. If Outside_dem_is_error is false, we return a height of 0
/// outside of the range of the data, otherwise an exception is thrown
/// when an attempt is made to retrieve an height outside of the
/// range.
///
/// You can optionally pass the desired tile size. If you don't pass
/// this in, we use the blocking size of the underlying dataset.
///
/// Height_scale, if given, is the factor from the file's values to
/// meters, used instead of the unit the file states (see the class
/// comment).
//-----------------------------------------------------------------------

GdalDem::GdalDem(const std::string& Fname, const std::shared_ptr<Datum>& D,
                 int Band_id, bool Outside_dem_is_error, int Number_tile,
                 int Tile_number_line, int Tile_number_sample,
                 const std::optional<double>& Height_scale)
  : height_scale_argument_(Height_scale)
{
  initialize(ArchivePath(Fname), D, Band_id, Outside_dem_is_error, Number_tile,
             Tile_number_line, Tile_number_sample);
}

//-----------------------------------------------------------------------
/// Initialize data.
//-----------------------------------------------------------------------

void GdalDem::initialize(const ArchivePath& Fname,
                         const std::shared_ptr<Datum>& D, int Band_id,
                         bool Outside_dem_is_error, int Number_tile,
                         int Tile_number_line, int Tile_number_sample)
{
  fname = Fname;
  band_id_ = Band_id;
  switch(gdal_band_type(Fname.resolved(), Band_id)) {
  case GDT_Byte:
    initialize_type<GByte>(Fname, D, Band_id, Number_tile, Outside_dem_is_error,
                           Tile_number_line, Tile_number_sample);
    break;
  case GDT_UInt16:
    initialize_type<GUInt16>(Fname, D, Band_id, Number_tile,
                             Outside_dem_is_error, Tile_number_line,
                             Tile_number_sample);
    break;
  case GDT_Int16:
    initialize_type<GInt16>(Fname, D, Band_id, Number_tile,
                            Outside_dem_is_error, Tile_number_line,
                            Tile_number_sample);
    break;
  case GDT_UInt32:
    initialize_type<GUInt32>(Fname, D, Band_id, Number_tile,
                             Outside_dem_is_error, Tile_number_line,
                             Tile_number_sample);
    break;
  case GDT_Int32:
    initialize_type<GInt32>(Fname, D, Band_id, Number_tile,
                            Outside_dem_is_error, Tile_number_line,
                            Tile_number_sample);
    break;
  case GDT_Float32:
    initialize_type<float>(Fname, D, Band_id, Number_tile, Outside_dem_is_error,
                           Tile_number_line, Tile_number_sample);
    break;
  case GDT_Float64:
    initialize_type<double>(Fname, D, Band_id, Number_tile,
                            Outside_dem_is_error, Tile_number_line,
                            Tile_number_sample);
    break;
  default:
    throw Exception("Unrecognized data type");
  }
}

//-----------------------------------------------------------------------
/// The height scale the file states: its band's unit type, else the
/// unit of its vertical CRS, else the unit of its projection (see the
/// class comment).
//-----------------------------------------------------------------------

double GdalDem::file_height_scale(const GdalBase& G) const
{
  const std::string unit = G.unit_type();
  if(unit.find_first_not_of(" \t") != std::string::npos) {
    if(auto s = gdal_length_unit_scale(unit))
      return *s;
    Exception e;
    e << "GdalDem: the band unit type \"" << unit << "\" of band " << band_id_
      << " of the file " << fname.resolved()
      << " isn't a length unit we know (m, ft, US survey foot). Give the "
      << "factor from the file's values to meters as the Height_scale "
      << "argument.";
    throw e;
  }
  if(auto s = G.vertical_linear_unit_scale())
    return *s;
  return G.linear_unit_scale();
}
