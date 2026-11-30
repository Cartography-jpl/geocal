#include "gdal_multi_band.h"
#include <memory>
#include "gdal_raster_image.h"
#include "geocal_serialize_support.h"

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION

template<class Archive>
void GdalMultiBand::serialize([[maybe_unused]] Archive& ar,
                              [[maybe_unused]] const unsigned int version)
{
  // The bands are made again from the file by the constructor
  // (load_construct_data), so they share one dataset as when opened.
  GEOCAL_GENERIC_BASE(RasterImageMultiBand);
  GEOCAL_BASE(RasterImageMultiBandVariable, RasterImageMultiBand);
  GEOCAL_BASE(GdalMultiBand, RasterImageMultiBandVariable);
}

GEOCAL_IMPLEMENT(GdalMultiBand);

template<class Archive>
void boost::serialization::save_construct_data(
    Archive& ar, const GdalMultiBand* d,
    [[maybe_unused]] const unsigned int version)
{
  // Local primitive types, which aren't tracked (as GdalRasterImage).
  std::shared_ptr<GdalRasterImage> g = d->gdal_raster_image(0);
  if(!g || g->gdal_data_base().archive_paths().empty())
    throw GeoCal::Exception(
        "Can't serialize a GdalMultiBand that wasn't opened from a file");
  std::string file_name = g->gdal_data_base().archive_paths()[0].save_name();
  bool update = g->update();
  int number_tile = g->number_tile();
  int number_tile_line = g->number_tile_line();
  int number_tile_sample = g->number_tile_sample();
  ar << GEOCAL_NVP(file_name) << GEOCAL_NVP(number_tile) << GEOCAL_NVP(update)
     << GEOCAL_NVP(number_tile_line) << GEOCAL_NVP(number_tile_sample);
}

template<class Archive>
void boost::serialization::load_construct_data(
    Archive& ar, GdalMultiBand* d, [[maybe_unused]] const unsigned int version)
{
  std::string file_name;
  int number_tile, number_tile_line, number_tile_sample;
  bool update;
  ar >> GEOCAL_NVP(file_name) >> GEOCAL_NVP(number_tile) >>
      GEOCAL_NVP(update) >> GEOCAL_NVP(number_tile_line) >>
      GEOCAL_NVP(number_tile_sample);
  // Relative to the archive's directory, not the current one.
  ::new(d) GdalMultiBand(GeoCal::ArchivePath(file_name), number_tile, update,
                         number_tile_line, number_tile_sample);
}

template void boost::serialization::save_construct_data(
    boost::archive::polymorphic_oarchive& ar, const GdalMultiBand* d,
    const unsigned int version);

template void boost::serialization::load_construct_data(
    boost::archive::polymorphic_iarchive& ar, GdalMultiBand* d,
    const unsigned int version);

#endif

//-----------------------------------------------------------------------
/// Open a file, with its name as an ArchivePath (relative names are
/// resolved against the directory of an archive being read). Used to
/// read a GdalMultiBand from an archive.
//-----------------------------------------------------------------------

GdalMultiBand::GdalMultiBand(const ArchivePath& Fname, int Number_tile,
                             bool Update, int Tile_number_line,
                             int Tile_number_sample)
{
  std::shared_ptr<GdalRasterImage> g = std::make_shared<GdalRasterImage>(
      Fname, 1, Number_tile, Update, Tile_number_line, Tile_number_sample);
  raster_image_.emplace_back(g);
  gd = g->data_set();
  // b is 1 based.
  for(int b = 2; b <= gd->GetRasterCount(); ++b)
    raster_image_.emplace_back(std::make_shared<GdalRasterImage>(
        gd, b, Number_tile, Tile_number_line, Tile_number_sample));
}

//-----------------------------------------------------------------------
/// Constructor.
//-----------------------------------------------------------------------

GdalMultiBand::GdalMultiBand(const std::string& Fname, int Number_tile,
                             int Tile_number_line, int Tile_number_sample)
{
  // The first band takes the tiling too (it took the defaults)
  std::shared_ptr<GdalRasterImage> g = std::make_shared<GdalRasterImage>(
      Fname, 1, Number_tile, false, Tile_number_line, Tile_number_sample);
  raster_image_.emplace_back(g);
  gd = g->data_set();
  // b is 1 based.
  for(int b = 2; b <= gd->GetRasterCount(); ++b)
    raster_image_.emplace_back(std::make_shared<GdalRasterImage>(
        gd, b, Number_tile, Tile_number_line, Tile_number_sample));
}

//-----------------------------------------------------------------------
/// Variation that takes extra arguments and uses GDALOpenEx instead
/// of GDALOpen
//-----------------------------------------------------------------------

GdalMultiBand::GdalMultiBand(const std::string& Fname, int Number_tile,
                             const std::string& Allowed_drivers,
                             const std::string& Open_options,
                             const std::string& Sibling_files,
                             int Tile_number_line, int Tile_number_sample)
{
  std::shared_ptr<GdalRasterImage> g = std::make_shared<GdalRasterImage>(
      Fname, 1, Allowed_drivers, Open_options, Sibling_files, Number_tile,
      false, Tile_number_line, Tile_number_sample);
  raster_image_.emplace_back(g);
  gd = g->data_set();
  // b is 1 based.
  for(int b = 2; b <= gd->GetRasterCount(); ++b)
    raster_image_.emplace_back(std::make_shared<GdalRasterImage>(
        gd, b, Number_tile, Tile_number_line, Tile_number_sample));
}

//-----------------------------------------------------------------------
/// Create a new file. All the arguments here are the same as for
/// GdalRasterImage.
//-----------------------------------------------------------------------

GdalMultiBand::GdalMultiBand(const std::string& Fname,
                             const std::string& Driver_name, int Number_line,
                             int Number_sample, int Number_band, int Dt,
                             const std::string& Options, int Number_tile,
                             int Tile_number_line, int Tile_number_sample)
{
  std::shared_ptr<GdalRasterImage> g = std::make_shared<GdalRasterImage>(
      Fname, Driver_name, Number_line, Number_sample, Number_band, Dt, Options,
      Number_tile, Tile_number_line, Tile_number_sample);
  raster_image_.emplace_back(g);
  gd = g->data_set();
  // b is 1 based.
  for(int b = 2; b <= gd->GetRasterCount(); ++b)
    raster_image_.emplace_back(std::make_shared<GdalRasterImage>(gd, b));
}

//-----------------------------------------------------------------------
/// Create a new GdalMultiBand from and an existing GDAL dataset using
/// the CreateCopy command.
//-----------------------------------------------------------------------

GdalMultiBand::GdalMultiBand(const std::string& Fname,
                             const std::string& Driver_name,
                             const GdalRasterImage& Source,
                             const std::string& Options, bool Log_progress,
                             int Number_tile, int Tile_number_line,
                             int Tile_number_sample)
{
  std::shared_ptr<GdalRasterImage> g = std::make_shared<GdalRasterImage>(
      Fname, Driver_name, Source, Options, Log_progress, 1, Number_tile,
      Tile_number_line, Tile_number_sample);
  raster_image_.emplace_back(g);
  gd = g->data_set();
  // b is 1 based.
  for(int b = 2; b <= gd->GetRasterCount(); ++b)
    raster_image_.emplace_back(std::make_shared<GdalRasterImage>(
        gd, b, Number_tile, Tile_number_line, Tile_number_sample));
}

//-----------------------------------------------------------------------
/// Create a new GdalMultiBand from and an existing GDAL dataset using
/// the CreateCopy command.
//-----------------------------------------------------------------------

GdalMultiBand::GdalMultiBand(const std::string& Fname,
                             const std::string& Driver_name,
                             const GdalMultiBand& Source,
                             const std::string& Options, bool Log_progress,
                             int Number_tile, int Tile_number_line,
                             int Tile_number_sample)
{
  gd = gdal_create_copy(Fname, Driver_name, *Source.data_set(), Options,
                        Log_progress);
  // b is 1 based.
  for(int b = 1; b <= gd->GetRasterCount(); ++b)
    raster_image_.emplace_back(std::make_shared<GdalRasterImage>(
        gd, b, Number_tile, Tile_number_line, Tile_number_sample));
}

//-----------------------------------------------------------------------
/// Copy the RasterImageMultiBand into a new file. We copy map and RPC
/// information (if found) from the first band in RasterImageMultiBand.
//-----------------------------------------------------------------------

void GdalMultiBand::save(const std::string& Oname, const std::string& Driver,
                         const RasterImageMultiBand& d, bool Log_progress,
                         int Dt, const std::string& Options)
{
  GdalMultiBand m(Oname, Driver, d.raster_image(0).number_line(),
                  d.raster_image(0).number_sample(), d.number_band(), Dt,
                  Options);
  if(d.raster_image(0).has_map_info())
    m.set_map_info(d.raster_image(0).map_info());
  if(d.raster_image(0).has_rpc())
    m.set_rpc(d.raster_image(0).rpc());
  // Just leave RSM off, we don't have to write out. This
  // should perhaps be treated as an error, but for now just
  // drop RSM
  // if(d.raster_image(0).has_rsm())
  //   throw Exception("Don't support RSM yet");
  copy(d, m, Log_progress);
}

//-----------------------------------------------------------------------
/// Flush data to disk for all bands.
//-----------------------------------------------------------------------

void GdalMultiBand::flush() const
{
  for(const std::shared_ptr<RasterImage>& braw : raster_image_) {
    std::shared_ptr<GdalRasterImage> b =
        std::dynamic_pointer_cast<GdalRasterImage>(braw);
    if(b)
      b->flush();
  }
}

//-----------------------------------------------------------------------
/// Flush data to disk for all bands and close file. You don't
/// normally need to call this directly, since the destructor of the
/// files automatically does this. But this can be useful in some cases.
//-----------------------------------------------------------------------

void GdalMultiBand::close()
{
  for(const std::shared_ptr<RasterImage>& braw : raster_image_) {
    std::shared_ptr<GdalRasterImage> b =
        std::dynamic_pointer_cast<GdalRasterImage>(braw);
    if(b)
      b->close();
  }
  // Release our reference too, otherwise the dataset (and the file)
  // stays open. Throws if that closes the file and writing it failed.
  gdal_close_dataset(gd);
}

void GdalMultiBand::print(std::ostream& Os) const
{
  // A file we created (rather than opened) has no file names recorded
  std::vector<std::string> fn = gdal_raster_image(0)->file_names();
  Os << "GdalMultiBand\n"
     << "  Filename: " << (fn.empty() ? std::string("") : fn[0]) << "\n";
}

//-----------------------------------------------------------------------
/// Set the RPC of the file, and of each band (finding 126: only the
/// file's was set, so the band objects had none until it was opened
/// again).
//-----------------------------------------------------------------------

void GdalMultiBand::set_rpc(const Rpc& R)
{
  gdal_rpc(*open_data_set(), R);
  for(int i = 0; i < number_band(); ++i) {
    std::shared_ptr<GdalRasterImage> g = gdal_raster_image(i);
    if(g)
      g->set_rpc(R);
  }
}

//-----------------------------------------------------------------------
/// Set the map of the file, and of each band (finding 126).
//-----------------------------------------------------------------------

void GdalMultiBand::set_map_info(const MapInfo& M)
{
  gdal_map_info(*open_data_set(), M);
  for(int i = 0; i < number_band(); ++i) {
    std::shared_ptr<GdalRasterImage> g = gdal_raster_image(i);
    if(g)
      g->set_map_info(M);
  }
}
