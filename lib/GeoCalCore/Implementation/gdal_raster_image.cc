#include "gdal_raster_image.h"
#include "string_to_number.h"
#include "memory_raster_image.h"
#include "geocal_serialize_support.h"
#include <array>
#include <iostream>
#include <memory>
#include <utility>
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION

template<class Archive>
void GdalRasterImage::serialize([[maybe_unused]] Archive& ar,
                                [[maybe_unused]] const unsigned int version)
{
  GEOCAL_BASE(GdalRasterImage, RasterImage);
  GEOCAL_GENERIC_BASE(RasterImage);
  // Nothing more to do.
}

GEOCAL_IMPLEMENT(GdalRasterImage);

template<class Archive>
void boost::serialization::save_construct_data(
    Archive& ar, const GdalRasterImage* d,
    [[maybe_unused]] const unsigned int version)
{
  // Note although we are using local variables, we don't run into the
  // object serialization tracking problem because all these types are
  // primitive so they aren't tracked.
  // The name to write for this archive (ArchivePath::save_name).
  if(d->gdal_data_base().archive_paths().empty())
    throw GeoCal::Exception(
        "Can't serialize a GdalRasterImage that wasn't opened from a file");
  std::string file_name = d->gdal_data_base().archive_paths()[0].save_name();
  int band_id = d->band_id();
  bool update = d->update();
  int number_tile = d->number_tile();
  int number_tile_line = d->number_tile_line();
  int number_tile_sample = d->number_tile_sample();
  ar << GEOCAL_NVP(file_name) << GEOCAL_NVP(band_id) << GEOCAL_NVP(number_tile)
     << GEOCAL_NVP(update) << GEOCAL_NVP(number_tile_line)
     << GEOCAL_NVP(number_tile_sample);
}

template<class Archive>
void boost::serialization::load_construct_data(
    Archive& ar, GdalRasterImage* d,
    [[maybe_unused]] const unsigned int version)
{
  // Note although we are using local variables, we don't run into the
  // object serialization tracking problem because all these types are
  // primitive so they aren't tracked.
  std::string file_name;
  int band_id, number_tile, number_tile_line, number_tile_sample;
  bool update;
  ar >> GEOCAL_NVP(file_name) >> GEOCAL_NVP(band_id) >>
      GEOCAL_NVP(number_tile) >> GEOCAL_NVP(update) >>
      GEOCAL_NVP(number_tile_line) >> GEOCAL_NVP(number_tile_sample);
  // Relative to the archive's directory, not the current one.
  ::new(d) GdalRasterImage(GeoCal::ArchivePath(file_name), band_id, number_tile,
                           update, number_tile_line, number_tile_sample);
}

template void boost::serialization::save_construct_data(
    boost::archive::polymorphic_oarchive& ar, const GdalRasterImage* d,
    const unsigned int version);

template void boost::serialization::load_construct_data(
    boost::archive::polymorphic_iarchive& ar, GdalRasterImage* d,
    const unsigned int version);

#endif

/****************************************************************/ /**
  This is a simple class that has a number of bands all in memory. 
  When close() or the destructor is called, this is then written
  out to an Erdas file. The includes calculating statistics and image
  pyramid. 
*******************************************************************/

class ErdasBands {
public:
  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  ErdasBands(std::string Fname, int Number_line, int Number_sample,
             int Number_band, int Dt, int Fill_value = 0)
    : fname(std::move(Fname))
  {
    range_min_check(Number_band, 1);
    image_.push_back(std::make_shared<GdalRasterImage>(
        "", "MEM", Number_line, Number_sample, Number_band, Dt));
    for(int i = 1; i < Number_band; ++i)
      image_.push_back(
          std::make_shared<GdalRasterImage>(image(0).data_set(), i + 1));
    for(int i = 0; i < Number_band; ++i)
      image_[static_cast<std::size_t>(i)]->raster_band().SetNoDataValue(
          Fill_value);
  }
  ErdasBands(const ErdasBands&) = delete;
  ErdasBands& operator=(const ErdasBands&) = delete;
  virtual ~ErdasBands()
  {
    // A destructor can't throw. Call close() first to get its errors.
    try {
      close();
    } catch(const std::exception& e) {
      std::cerr << "Error closing ErdasBands in its destructor: " << e.what()
                << "\n";
    }
  }

  //-----------------------------------------------------------------------
  /// Close the file. This copies the data from memory and writes it out
  /// to the Erdas file. At the same time, we generate statistics and
  /// the image pyramids.
  //-----------------------------------------------------------------------

  void close()
  {
    // Mark closed first, so a failure isn't tried again by the destructor.
    if(is_closed)
      return;
    is_closed = true;
    gdal_create_erdas(fname, *image(0).data_set());
  }

  //-----------------------------------------------------------------------
  /// Set the mapinfo
  //-----------------------------------------------------------------------
  void set_map_info(const MapInfo& Mi)
  {
    for(std::shared_ptr<GdalRasterImage>& i : image_)
      i->set_map_info(Mi);
  }

  //-----------------------------------------------------------------------
  /// Return the GdalRasterImage for the given band.
  //-----------------------------------------------------------------------

  const GdalRasterImage& image(int band) const
  {
    range_check(band, 0, number_band());
    return *image_[static_cast<std::size_t>(band)];
  }

  //-----------------------------------------------------------------------
  /// Return the GdalRasterImage for the given band.
  //-----------------------------------------------------------------------

  GdalRasterImage& image(int band)
  {
    range_check(band, 0, number_band());
    return *image_[static_cast<std::size_t>(band)];
  }

  //-----------------------------------------------------------------------
  /// Number of bands of data.
  //-----------------------------------------------------------------------

  int number_band() const { return static_cast<int>(image_.size()); }
private:
  std::vector<std::shared_ptr<GdalRasterImage>> image_;
  bool is_closed{false};
  std::string fname;
};

//-----------------------------------------------------------------------
/// Constructor to create a new file. This is a thin wrapper around
/// the GDAL library that gets the requested driver and creates the
/// file with the given options.
///
/// We create a file with the given number of bands, but this always
/// opens band 1. However you can use the GDALDataset created in other
/// GdalRasterImage to write the other bands.
///
/// Because the option interface of GDAL is a bit awkward to use, we
/// supply an interface that takes a single string, with the options
/// separated by " ", so for example for a TIFF file we might have
/// "TILED=YES BLOCKXSIZE=1024 BLOCKYSIZE=1024"
//-----------------------------------------------------------------------

GdalRasterImage::GdalRasterImage(const std::string& Fname,
                                 const std::string& Driver_name,
                                 int Number_line, int Number_sample,
                                 int Number_band, int Dt,
                                 const std::string& Options, int Number_tile,
                                 int Tile_number_line, int Tile_number_sample)
{
  std::shared_ptr<GDALDataset> data_set =
      gdal_create_dataset(Fname, Driver_name, Number_line, Number_sample,
                          Number_band, static_cast<GDALDataType>(Dt), Options);
  switch(Dt) {
  case GDT_Byte:
    initialize<GByte>(data_set, 1, Number_tile, Tile_number_line,
                      Tile_number_sample);
    break;
  case GDT_UInt16:
    initialize<GUInt16>(data_set, 1, Number_tile, Tile_number_line,
                        Tile_number_sample);
    break;
  case GDT_Int16:
    initialize<GInt16>(data_set, 1, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  case GDT_UInt32:
    initialize<GUInt32>(data_set, 1, Number_tile, Tile_number_line,
                        Tile_number_sample);
    break;
  case GDT_Int32:
    initialize<GInt32>(data_set, 1, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  case GDT_Float32:
    initialize<float>(data_set, 1, Number_tile, Tile_number_line,
                      Tile_number_sample);
    break;
  case GDT_Float64:
    initialize<double>(data_set, 1, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  default:
    throw Exception("Unrecognized data type");
  }
}

//-----------------------------------------------------------------------
/// Constructor to create a new file. This is a thin wrapper around
/// the GDAL library that gets the requested driver and creates the
/// file with the given options.
///
/// We create a file with the given number of bands, but this always
/// opens band 1. However you can use the GDALDataset created in other
/// GdalRasterImage to write the other bands.
///
/// Because the option interface of GDAL is a bit awkward to use, we
/// supply an interface that takes a single string, with the options
/// separated by " ", so for example for a TIFF file we might have
/// "TILED=YES BLOCKXSIZE=1024 BLOCKYSIZE=1024"
//-----------------------------------------------------------------------

GdalRasterImage::GdalRasterImage(const std::string& Fname,
                                 const std::string& Driver_name,
                                 const MapInfo& Mi, int Number_band, int Dt,
                                 const std::string& Options, int Number_tile,
                                 int Tile_number_line, int Tile_number_sample)
{
  std::shared_ptr<GDALDataset> data_set = gdal_create_dataset(
      Fname, Driver_name, Mi.number_y_pixel(), Mi.number_x_pixel(), Number_band,
      static_cast<GDALDataType>(Dt), Options);
  switch(Dt) {
  case GDT_Byte:
    initialize<GByte>(data_set, 1, Number_tile, Tile_number_line,
                      Tile_number_sample);
    break;
  case GDT_UInt16:
    initialize<GUInt16>(data_set, 1, Number_tile, Tile_number_line,
                        Tile_number_sample);
    break;
  case GDT_Int16:
    initialize<GInt16>(data_set, 1, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  case GDT_UInt32:
    initialize<GUInt32>(data_set, 1, Number_tile, Tile_number_line,
                        Tile_number_sample);
    break;
  case GDT_Int32:
    initialize<GInt32>(data_set, 1, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  case GDT_Float32:
    initialize<float>(data_set, 1, Number_tile, Tile_number_line,
                      Tile_number_sample);
    break;
  case GDT_Float64:
    initialize<double>(data_set, 1, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  default:
    throw Exception("Unrecognized data type");
  }
  gdal_data_base_->map_info(Mi);
  map_info_ = std::make_shared<MapInfo>(Mi);
}

//-----------------------------------------------------------------------
/// Constructor to read and/or write a new file (or an existing file
/// where you want to share the GDALDataset with some other object).
/// This constructor doesn't try to actually create the file, that is
/// done outside of this class. Normally, you just call
/// GDALDriver::Create for whatever driver you are using (see the GDAL
/// documentation at the web site listed above for details).
///
/// You can optionally pass the desired tile size. If you don't pass
/// this in, we use the blocking size of the underlying dataset.
//-----------------------------------------------------------------------

GdalRasterImage::GdalRasterImage(const std::shared_ptr<GDALDataset>& Data_set,
                                 int Band_id, int Number_tile,
                                 int Tile_number_line, int Tile_number_sample)
{
  if(!Data_set)
    throw Exception("Data_set is null");
  // Data_set may already be in use by another object.
  GDALDataType dt;
  {
    const std::scoped_lock lk(gdal_dataset_mutex(*Data_set));
    range_check(Band_id, 1, Data_set->GetRasterCount() + 1);
    dt = Data_set->GetRasterBand(Band_id)->GetRasterDataType();
  }
  switch(dt) {
  case GDT_Byte:
    initialize<GByte>(Data_set, Band_id, Number_tile, Tile_number_line,
                      Tile_number_sample);
    break;
  case GDT_UInt16:
    initialize<GUInt16>(Data_set, Band_id, Number_tile, Tile_number_line,
                        Tile_number_sample);
    break;
  case GDT_Int16:
    initialize<GInt16>(Data_set, Band_id, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  case GDT_UInt32:
    initialize<GUInt32>(Data_set, Band_id, Number_tile, Tile_number_line,
                        Tile_number_sample);
    break;
  case GDT_Int32:
    initialize<GInt32>(Data_set, Band_id, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  case GDT_Float32:
    initialize<float>(Data_set, Band_id, Number_tile, Tile_number_line,
                      Tile_number_sample);
    break;
  case GDT_Float64:
    initialize<double>(Data_set, Band_id, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  default:
    throw Exception("Unrecognized data type");
  }
}

//-----------------------------------------------------------------------
/// Copy an existing GdalRasterImage using CreateCopy.
//-----------------------------------------------------------------------

GdalRasterImage::GdalRasterImage(const std::string& Fname,
                                 const std::string& Driver_name,
                                 const GdalRasterImage& Source,
                                 const std::string& Options, bool Log_progress,
                                 int Band_id, int Number_tile,
                                 int Tile_number_line, int Tile_number_sample)
{
  // Check before the copy is written.
  int nband = Source.data_set()->GetRasterCount();
  if(Band_id < 1 || Band_id > nband) {
    Exception e;
    e << "GdalRasterImage copy of " << Source.data_set()->GetDescription()
      << " to " << Fname << ": band " << Band_id << " isn't there (the "
      << "source has " << nband << " bands, numbered from 1)";
    throw e;
  }
  std::shared_ptr<GDALDataset> ds = gdal_create_copy(
      Fname, Driver_name, *Source.data_set(), Options, Log_progress);
  switch(ds->GetRasterBand(Band_id)->GetRasterDataType()) {
  case GDT_Byte:
    initialize<GByte>(ds, Band_id, Number_tile, Tile_number_line,
                      Tile_number_sample);
    break;
  case GDT_UInt16:
    initialize<GUInt16>(ds, Band_id, Number_tile, Tile_number_line,
                        Tile_number_sample);
    break;
  case GDT_Int16:
    initialize<GInt16>(ds, Band_id, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  case GDT_UInt32:
    initialize<GUInt32>(ds, Band_id, Number_tile, Tile_number_line,
                        Tile_number_sample);
    break;
  case GDT_Int32:
    initialize<GInt32>(ds, Band_id, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  case GDT_Float32:
    initialize<float>(ds, Band_id, Number_tile, Tile_number_line,
                      Tile_number_sample);
    break;
  case GDT_Float64:
    initialize<double>(ds, Band_id, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  default:
    throw Exception("Unrecognized data type");
  }
}

GdalRasterImage::GdalRasterImage(const std::shared_ptr<GDALDataset>& Data_set,
                                 GDALRasterBand* Rb, int Number_tile,
                                 int Tile_number_line, int Tile_number_sample)
{
  if(!Data_set)
    throw Exception("Data_set is null");
  // Data_set may already be in use by another object.
  GDALDataType dt;
  {
    const std::scoped_lock lk(gdal_dataset_mutex(*Data_set));
    dt = Rb->GetRasterDataType();
  }
  switch(dt) {
  case GDT_Byte:
    initialize<GByte>(Data_set, Rb, Number_tile, Tile_number_line,
                      Tile_number_sample);
    break;
  case GDT_UInt16:
    initialize<GUInt16>(Data_set, Rb, Number_tile, Tile_number_line,
                        Tile_number_sample);
    break;
  case GDT_Int16:
    initialize<GInt16>(Data_set, Rb, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  case GDT_UInt32:
    initialize<GUInt32>(Data_set, Rb, Number_tile, Tile_number_line,
                        Tile_number_sample);
    break;
  case GDT_Int32:
    initialize<GInt32>(Data_set, Rb, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  case GDT_Float32:
    initialize<float>(Data_set, Rb, Number_tile, Tile_number_line,
                      Tile_number_sample);
    break;
  case GDT_Float64:
    initialize<double>(Data_set, Rb, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  default:
    throw Exception("Unrecognized data type");
  }
}

//-----------------------------------------------------------------------
/// Set the map info. This overwrites whatever was previously set.
///
/// The map is set on the file and on this object. Another
/// GdalRasterImage of the same file (another band opened separately,
/// say) keeps the map it read when it was opened: open the other band
/// objects after setting the map. (GdalMultiBand::set_map_info sets
/// it on all of its bands.) This throws for an overview (a reduced
/// size band) of the file.
//-----------------------------------------------------------------------

void GdalRasterImage::set_map_info(const MapInfo& Mi)
{
  gdal_data_base_->map_info(Mi);
  map_info_ = std::make_shared<MapInfo>(Mi);
}

//-----------------------------------------------------------------------
/// GCPs. This is an array of Line, Sample, GCP X, GCP y, GCP z.
/// We should probably clean this up into a set of ImageCoordinate and
/// GroundCoordinate, but for now we'll just use this simpler interface.
//-----------------------------------------------------------------------

blitz::Array<double, 2> GdalRasterImage::gcps() const
{
  const auto lk = gdal_data_base().lock();
  if(!has_gcps())
    throw Exception("No gcps");
  int ngcp = data_set()->GetGCPCount();
  blitz::Array<double, 2> res(ngcp, 5);
  const GDAL_GCP* gcp = data_set()->GetGCPs();
  for(int i = 0; i < ngcp; ++i) {
    res(i, 0) = gcp[i].dfGCPLine;
    res(i, 1) = gcp[i].dfGCPPixel;
    res(i, 2) = gcp[i].dfGCPX;
    res(i, 3) = gcp[i].dfGCPY;
    res(i, 4) = gcp[i].dfGCPZ;
  }
  return res;
}

//-----------------------------------------------------------------------
/// In AFIDS, we calculate what is called the "nitf corners". This
/// gives approximate corner coordinates for an image. Depending on
/// the application, it can be useful to treat this as an approximate
/// MapInfo.
///
/// The corners are taken to be the outer corners of the image (image
/// coordinates -0.5 and size - 0.5), as afids writes and reads them,
/// and as gdal_rpc and VicarFile write them (bug hunt finding 122).
/// GDAL places the GCPs of the same NITF IGEOLO corners at the corner
/// pixel centres, half a pixel inside, so for a NITF whose corners GDAL
/// wrote from a geotransform this is half a pixel off at each corner.
/// See claude_notes/rpc_and_nitf_corner_pixel_convention.md.
///
/// This return a null pointer if we don't have the NITF corner metadata.
//-----------------------------------------------------------------------

std::shared_ptr<MapInfo>
GdalRasterImage::map_info_from_nitf_corner(bool Approx_ok) const
{
  if(!has_metadata("NITF_CORNERLAT1") || !has_metadata("NITF_CORNERLAT2") ||
     !has_metadata("NITF_CORNERLAT3") || !has_metadata("NITF_CORNERLAT4") ||
     !has_metadata("NITF_CORNERLON1") || !has_metadata("NITF_CORNERLON2") ||
     !has_metadata("NITF_CORNERLON3") || !has_metadata("NITF_CORNERLON4"))
    return std::shared_ptr<MapInfo>();
  // Only the coordinates are used, so the GCPs don't need the id and
  // info strings GDALInitGCPs would allocate.
  std::array<GDAL_GCP, 4> gcps{};
  // GDAL pixel coordinates: the outer corners of the image are at 0
  // and the size.
  gcps[0].dfGCPPixel = 0;
  gcps[0].dfGCPLine = 0;
  gcps[1].dfGCPPixel = number_sample();
  gcps[1].dfGCPLine = 0;
  gcps[2].dfGCPPixel = number_sample();
  gcps[2].dfGCPLine = number_line();
  gcps[3].dfGCPPixel = 0;
  gcps[3].dfGCPLine = number_line();
  gcps[0].dfGCPX =
      parse_double(metadata<std::string>("NITF_CORNERLON1").c_str());
  gcps[0].dfGCPY =
      parse_double(metadata<std::string>("NITF_CORNERLAT1").c_str());
  gcps[1].dfGCPX =
      parse_double(metadata<std::string>("NITF_CORNERLON2").c_str());
  gcps[1].dfGCPY =
      parse_double(metadata<std::string>("NITF_CORNERLAT2").c_str());
  gcps[2].dfGCPX =
      parse_double(metadata<std::string>("NITF_CORNERLON3").c_str());
  gcps[2].dfGCPY =
      parse_double(metadata<std::string>("NITF_CORNERLAT3").c_str());
  gcps[3].dfGCPX =
      parse_double(metadata<std::string>("NITF_CORNERLON4").c_str());
  gcps[3].dfGCPY =
      parse_double(metadata<std::string>("NITF_CORNERLAT4").c_str());
  blitz::Array<double, 1> parm(6);
  int status =
      GDALGCPsToGeoTransform(static_cast<int>(gcps.size()), gcps.data(),
                             parm.data(), (Approx_ok ? TRUE : FALSE));
  if(!status)
    throw Exception("Call to GDALGCPsToGeoTransform failed");
  std::shared_ptr<CoordinateConverter> conv(new GeodeticConverter());
  return std::make_shared<MapInfo>(conv, parm, number_sample(), number_line());
}

//-----------------------------------------------------------------------
/// Set the RPC info. This overwrites whatever was previously set.
///
/// As set_map_info: other band objects of the same file keep what they
/// read, and this throws for an overview of the file. It also throws for
/// a file opened read only.
//-----------------------------------------------------------------------

void GdalRasterImage::set_rpc(const Rpc& R)
{
  gdal_data_base_->rpc(R);
  rpc_ = std::make_shared<Rpc>(R);
}

//-----------------------------------------------------------------------
/// Constructor to read and/or update an existing file.
///
/// Opening a `*.img` file for update can fail ("Trouble opening file")
/// with GDAL 3.13 and later even when the file is fine: GDAL's
/// MiraMonRaster driver, tried before ENVI, claims `.img` names and
/// refuses update access, and GDAL doesn't go on to ENVI. This is a
/// GDAL problem. Use the constructor that takes Allowed_drivers and
/// name the driver, e.g. GdalRasterImage(Fname, Band_id, "ENVI", "", "",
/// Number_tile, true), or set GDAL_SKIP=MiraMonRaster. See
/// claude_notes/gdal_miramon_img_update.md.
//-----------------------------------------------------------------------

GdalRasterImage::GdalRasterImage(const std::string& Fname, int Band_id,
                                 int Number_tile, bool Update,
                                 int Tile_number_line, int Tile_number_sample)
  : GdalRasterImage(ArchivePath(Fname), Band_id, Number_tile, Update,
                    Tile_number_line, Tile_number_sample)
{
}

//-----------------------------------------------------------------------
/// The same, for a name as written and resolved (e.g. read from an
/// archive). Opens the resolved name.
//-----------------------------------------------------------------------

GdalRasterImage::GdalRasterImage(const ArchivePath& Fname, int Band_id,
                                 int Number_tile, bool Update,
                                 int Tile_number_line, int Tile_number_sample)
{
  switch(gdal_band_type(Fname.resolved(), Band_id)) {
  case GDT_Byte:
    initialize<GByte>(Fname, Band_id, Number_tile, Update, Tile_number_line,
                      Tile_number_sample);
    break;
  case GDT_UInt16:
    initialize<GUInt16>(Fname, Band_id, Number_tile, Update, Tile_number_line,
                        Tile_number_sample);
    break;
  case GDT_Int16:
    initialize<GInt16>(Fname, Band_id, Number_tile, Update, Tile_number_line,
                       Tile_number_sample);
    break;
  case GDT_UInt32:
    initialize<GUInt32>(Fname, Band_id, Number_tile, Update, Tile_number_line,
                        Tile_number_sample);
    break;
  case GDT_Int32:
    initialize<GInt32>(Fname, Band_id, Number_tile, Update, Tile_number_line,
                       Tile_number_sample);
    break;
  case GDT_Float32:
    initialize<float>(Fname, Band_id, Number_tile, Update, Tile_number_line,
                      Tile_number_sample);
    break;
  case GDT_Float64:
    initialize<double>(Fname, Band_id, Number_tile, Update, Tile_number_line,
                       Tile_number_sample);
    break;
  default:
    throw Exception("Unrecognized data type");
  }
}

//-----------------------------------------------------------------------
/// Variation of Constructor to read and/or update an existing file
/// that uses more options to open the file, using GDALOpenEx instead
/// of GDALOpen.
///
/// Naming the driver in Allowed_drivers (e.g. "ENVI") is also the way
/// to open a `*.img` file for update with GDAL 3.13 and later, whose
/// MiraMonRaster driver otherwise claims it and refuses update access
/// (see the constructor without Allowed_drivers).
//-----------------------------------------------------------------------

GdalRasterImage::GdalRasterImage(const std::string& Fname, int Band_id,
                                 const std::string& Allowed_drivers,
                                 const std::string& Open_options,
                                 const std::string& Sibling_files,
                                 int Number_tile, bool Update,
                                 int Tile_number_line, int Tile_number_sample)
{
  std::shared_ptr<GDALDataset> data_set =
      gdal_openex(Fname, Update, Allowed_drivers, Open_options, Sibling_files);
  range_check(Band_id, 1, data_set->GetRasterCount() + 1);
  switch(data_set->GetRasterBand(Band_id)->GetRasterDataType()) {
  case GDT_Byte:
    initialize<GByte>(data_set, Band_id, Number_tile, Tile_number_line,
                      Tile_number_sample);
    break;
  case GDT_UInt16:
    initialize<GUInt16>(data_set, Band_id, Number_tile, Tile_number_line,
                        Tile_number_sample);
    break;
  case GDT_Int16:
    initialize<GInt16>(data_set, Band_id, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  case GDT_UInt32:
    initialize<GUInt32>(data_set, Band_id, Number_tile, Tile_number_line,
                        Tile_number_sample);
    break;
  case GDT_Int32:
    initialize<GInt32>(data_set, Band_id, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  case GDT_Float32:
    initialize<float>(data_set, Band_id, Number_tile, Tile_number_line,
                      Tile_number_sample);
    break;
  case GDT_Float64:
    initialize<double>(data_set, Band_id, Number_tile, Tile_number_line,
                       Tile_number_sample);
    break;
  default:
    throw Exception("Unrecognized data type");
  }
}

// Actual work of reading, parametrized by type.

template<class T>
inline std::vector<std::shared_ptr<RasterImage>>
do_read_all(const GdalRasterImage& d)
{
  const auto lk = d.gdal_data_base().lock();
  int n = d.gdal_data_base().data_set()->GetRasterCount();
  // The sizes in std::size_t: the int product wraps for an image of more
  // than 2^31 values (finding 127).
  auto band_size = static_cast<std::size_t>(d.number_line()) *
                   static_cast<std::size_t>(d.number_sample());
  std::shared_ptr<std::vector<T>> buf(
      new std::vector<T>(band_size * static_cast<std::size_t>(n)));
  int status = d.gdal_data_base().data_set()->RasterIO(
      GF_Read, 0, 0, d.number_sample(), d.number_line(),
      static_cast<void*>(&(*buf->begin())), d.number_sample(), d.number_line(),
      static_cast<GDALDataType>(GdalType::gdal_data_type<T>()), n, nullptr, 0,
      0, 0);
  if(status == CE_Failure)
    throw Exception("RasterIO failed");
  std::vector<std::shared_ptr<RasterImage>> res;
  res.reserve(static_cast<std::size_t>(n));
  for(int i = 0; i < n; ++i)
    res.push_back(std::shared_ptr<RasterImage>(new MemoryRasterImageRef<T>(
        buf, static_cast<std::size_t>(i) * band_size, d.number_line(),
        d.number_sample())));
  return res;
}

//-----------------------------------------------------------------------
/// For some formats, reading all of the data for all the bands at one
/// time is much quicker than reading each band separately (assuming
/// you actually want all the data). For example, for jpeg reading
/// three separate bands requires decompressing the data three times
/// while reading all at once only decompresses once. Since almost the
/// entire time reading jpeg is used in decompressing the data this
/// means it takes about three times as long to read all the bands as
/// to read them all at once.
///
/// This function reads all of the data into memory and returns
/// RasterImages that can be used to read the data.
//-----------------------------------------------------------------------

std::vector<std::shared_ptr<RasterImage>>
GdalRasterImage::read_all_bands(const std::string& Fname)
{
  GdalRasterImage img(Fname);

  switch(img.gdal_data_base().raster_band().GetRasterDataType()) {
  case GDT_Byte:
    return do_read_all<GByte>(img);
    break;
  case GDT_UInt16:
    return do_read_all<GUInt16>(img);
    break;
  case GDT_Int16:
    return do_read_all<GInt16>(img);
    break;
  case GDT_UInt32:
    return do_read_all<GUInt32>(img);
    break;
  case GDT_Int32:
    return do_read_all<GInt32>(img);
    break;
  case GDT_Float32:
    return do_read_all<float>(img);
    break;
  case GDT_Float64:
    return do_read_all<double>(img);
    break;
  default:
    throw Exception("Unrecognized data type");
  }
  // We never actually get here, but we put this in so the compiler
  // doesn't issue a warning. The warning doesn't hurt anything, but
  // we want to remove all warnings that aren't "real".
  std::vector<std::shared_ptr<RasterImage>> trash;
  return trash;
}

//-----------------------------------------------------------------------
/// Copy the given RasterImage into a new Erdas file. This
/// calculates the statistics and image pyramid needed by Erdas also.
/// The given Fill_value is excluded from the statistics calculation.
//-----------------------------------------------------------------------

void GdalRasterImage::save_to_erdas(const std::string& Oname,
                                    const RasterImage& Mi, int Dt,
                                    int Fill_value)
{
  ErdasBands b(Oname, Mi.number_line(), Mi.number_sample(), 1, Dt, Fill_value);
  if(Mi.has_map_info())
    b.set_map_info(Mi.map_info());
  copy(Mi, b.image(0));
}

//-----------------------------------------------------------------------
/// Copy the given RasterImages into a new Erdas file. This
/// calculates the statistics and image pyramid needed by Erdas also.
/// The given Fill_value is excluded from the statistics calculation.
//-----------------------------------------------------------------------

void GdalRasterImage::save_to_erdas(const std::string& Oname,
                                    const RasterImage& Mi_r,
                                    const RasterImage& Mi_g,
                                    const RasterImage& Mi_b, int Dt,
                                    int Fill_value)
{
  ErdasBands b(Oname, Mi_r.number_line(), Mi_r.number_sample(), 3, Dt,
               Fill_value);
  if(Mi_r.has_map_info())
    b.set_map_info(Mi_r.map_info());
  copy(Mi_r, b.image(0));
  copy(Mi_g, b.image(1));
  copy(Mi_b, b.image(2));
}

//-----------------------------------------------------------------------
/// Copy the given RasterImages into a new Erdas file. This
/// calculates the statistics and image pyramid needed by Erdas also.
/// The given Fill_value is excluded from the statistics calculation.
//-----------------------------------------------------------------------

void GdalRasterImage::save_to_erdas(
    const std::string& Oname, const RasterImage& Mi_r, const RasterImage& Mi_g,
    const RasterImage& Mi_b, const RasterImage& Mi_ir, int Dt, int Fill_value)
{
  ErdasBands b(Oname, Mi_r.number_line(), Mi_r.number_sample(), 4, Dt,
               Fill_value);
  if(Mi_r.has_map_info())
    b.set_map_info(Mi_r.map_info());
  copy(Mi_r, b.image(0));
  copy(Mi_g, b.image(1));
  copy(Mi_b, b.image(2));
  copy(Mi_ir, b.image(3));
  b.close();
}

//-----------------------------------------------------------------------
/// Copy the given RasterImages into a new Erdas file. This
/// calculates the statistics and image pyramid needed by Erdas also.
/// The given Fill_value is excluded from the statistics calculation.
//-----------------------------------------------------------------------

void GdalRasterImage::save_to_erdas(
    const std::string& Oname,
    const std::vector<std::shared_ptr<RasterImage>>& d, int Dt, int Fill_value)
{
  if(d.empty())
    return;
  ErdasBands b(Oname, d[0]->number_line(), d[0]->number_sample(),
               static_cast<int>(d.size()), Dt, Fill_value);
  if(d[0]->has_map_info())
    b.set_map_info(d[0]->map_info());
  for(int i = 0; i < b.number_band(); ++i)
    copy(*d[static_cast<std::size_t>(i)], b.image(i));
  b.close();
}

//-----------------------------------------------------------------------
/// Copy the given RasterImages into a new Erdas file. This
/// calculates the statistics and image pyramid needed by Erdas also.
/// The given Fill_value is excluded from the statistics calculation.
//-----------------------------------------------------------------------

void GdalRasterImage::save_to_erdas(const std::string& Oname,
                                    const RasterImageMultiBand& d, int Dt,
                                    int Fill_value)
{
  if(d.number_band() <= 0)
    return;
  ErdasBands b(Oname, d.raster_image(0).number_line(),
               d.raster_image(0).number_sample(), d.number_band(), Dt,
               Fill_value);
  if(d.raster_image(0).has_map_info())
    b.set_map_info(d.raster_image(0).map_info());
  for(int i = 0; i < b.number_band(); ++i)
    copy(d.raster_image(i), b.image(i));
  b.close();
}

//-----------------------------------------------------------------------
/// Copy the given RasterImages into a new file, using the given
/// driver and options. Some drivers only allow "CreateCopy" rather
/// than "Create", requiring us to use an intermediate memory version
/// of Gdal. In that case, set "require_copy" to true.
//-----------------------------------------------------------------------

void GdalRasterImage::save(const std::string& Oname, const std::string& Driver,
                           const std::vector<const RasterImage*>& d, int Dt,
                           const std::string& Option, bool Require_copy,
                           int Fill_value)
{
  if(d.empty())
    return;
  if(Require_copy) {
    GdalRasterImage mb("", "MEM", d[0]->number_line(), d[0]->number_sample(),
                       static_cast<int>(d.size()), Dt);
    if(Fill_value != -1000)
      mb.raster_band().SetNoDataValue(Fill_value);
    for(int i = 0; i < static_cast<int>(d.size()); ++i) {
      GdalRasterImage m(mb.data_set(), i + 1);
      if(Fill_value != -1000)
        m.raster_band().SetNoDataValue(Fill_value);
      if(d[0]->has_map_info())
        m.set_map_info(d[0]->map_info());
      if(d[0]->has_rpc())
        m.set_rpc(d[0]->rpc());
      // Just leave RSM off, we don't have to write out. This
      // should perhaps be treated as an error, but for now just
      // drop RSM
      // if(d[0]->has_rsm())
      // 	throw Exception("Don't support RSM yet");
      copy(*d[static_cast<std::size_t>(i)], m);
    }
    gdal_create_copy(Oname, Driver, *mb.data_set(), Option);
  } else {
    GdalRasterImage mb(Oname, Driver, d[0]->number_line(),
                       d[0]->number_sample(), static_cast<int>(d.size()), Dt,
                       Option);
    for(int i = 0; i < static_cast<int>(d.size()); ++i) {
      GdalRasterImage m(mb.data_set(), i + 1);
      if(Fill_value != -1000)
        m.raster_band().SetNoDataValue(Fill_value);
      if(d[0]->has_map_info())
        m.set_map_info(d[0]->map_info());
      if(d[0]->has_rpc())
        m.set_rpc(d[0]->rpc());
      // Just leave RSM off, we don't have to write out. This
      // should perhaps be treated as an error, but for now just
      // drop RSM
      // if(d[0]->has_rsm())
      // 	throw Exception("Don't support RSM yet");
      copy(*d[static_cast<std::size_t>(i)], m);
    }
  }
}

// See base class for description.
std::shared_ptr<RasterImage>
GdalRasterImage::overview(int Min_number_sample) const
{
  // This function doesn't actually work with GDAL 1.8.0, so instead
  // just go through all the overviews and we'll select the best one.
  //   GDALRasterBand* rb =
  //     gdal_data_base_->raster_band().GetRasterSampleOverview(Min_number_sample);

  const auto lk = gdal_data_base_->lock();
  int overview_index = -1;
  int nsamp = -1;
  for(int i = 0; i < gdal_data_base_->raster_band().GetOverviewCount(); ++i)
    if(gdal_data_base_->raster_band().GetOverview(i)->GetXSize() >
       Min_number_sample) {
      if(nsamp == -1 ||
         nsamp > gdal_data_base_->raster_band().GetOverview(i)->GetXSize()) {
        overview_index = i;
        nsamp = gdal_data_base_->raster_band().GetOverview(i)->GetXSize();
      }
    }

  // Don't bother returning a copy to this band, we just return a null
  // and let the calling routine handle this.

  if(overview_index == -1)
    return std::shared_ptr<RasterImage>();
  return std::shared_ptr<RasterImage>(new GdalRasterImage(
      gdal_data_base_->data_set(),
      gdal_data_base_->raster_band().GetOverview(overview_index)));
}
