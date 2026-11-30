#pragma once
#include "raster_image_multi_band_variable.h"
#include "gdal_raster_image.h"
#include "geocal_gdal.h"

namespace GeoCal {
/****************************************************************/ /**
  This is a set of Gdal RasterImages, one for each band.

  Thread safety: not thread safe; its bands share one GDALDataset (see
  GdalBase).
*******************************************************************/

class GdalMultiBand : public RasterImageMultiBandVariable {
public:
  explicit GdalMultiBand(const std::string& Fname, int Number_tile = 4,
                         int Tile_number_line = -1,
                         int Tile_number_sample = -1);
  GdalMultiBand(const std::string& Fname, int Number_tile,
                const std::string& Allowed_drivers,
                const std::string& Open_options = "",
                const std::string& Sibling_files = "",
                int Tile_number_line = -1, int Tile_number_sample = -1);
  GdalMultiBand(const ArchivePath& Fname, int Number_tile, bool Update,
                int Tile_number_line, int Tile_number_sample);
  GdalMultiBand(const std::string& Fname, const std::string& Driver_name,
                const GdalRasterImage& Source, const std::string& Options = "",
                bool Log_progress = false, int Number_tile = 4,
                int Tile_number_line = -1, int Tile_number_sample = -1);
  GdalMultiBand(const std::string& Fname, const std::string& Driver_name,
                const GdalMultiBand& Source, const std::string& Options = "",
                bool Log_progress = false, int Number_tile = 4,
                int Tile_number_line = -1, int Tile_number_sample = -1);
  GdalMultiBand(const std::string& Fname, const std::string& Driver_name,
                int Number_line, int Number_sample, int Number_band, int Dt,
                const std::string& Options = "", int Number_tile = 4,
                int Tile_number_line = -1, int Tile_number_sample = -1);
  void set_rpc(const Rpc& R);
  void set_map_info(const MapInfo& M);
  static void save(const std::string& Oname, const std::string& Driver,
                   const RasterImageMultiBand& d, bool Log_progress = false,
                   int Dt = GDT_Byte, const std::string& Options = "");
  void flush() const;
  void close();

  //-----------------------------------------------------------------------
  /// RasterImage, cast to GdalRasterImage.
  //-----------------------------------------------------------------------
  std::shared_ptr<GdalRasterImage> gdal_raster_image(int band) const
  {
    return std::dynamic_pointer_cast<GdalRasterImage>(raster_image_ptr(band));
  }

  //-----------------------------------------------------------------------
  /// The underlying dataset object.
  //-----------------------------------------------------------------------

  const std::shared_ptr<GDALDataset>& data_set() const { return gd; }
  void print(std::ostream& Os) const override;

private:
  std::shared_ptr<GDALDataset> gd;
  const std::shared_ptr<GDALDataset>& open_data_set() const
  {
    if(!gd)
      throw Exception("GdalMultiBand file is already closed");
    return gd;
  }
  GEOCAL_SERIALIZABLE();
};
}

// As GdalRasterImage: there is no default constructor, so the archive
// holds the constructor arguments (the file, from the first band).

namespace boost::serialization {
template<class Archive>
void save_construct_data(Archive& ar, const GeoCal::GdalMultiBand* d,
                         const unsigned int version);
template<class Archive>
void load_construct_data(Archive& ar, GeoCal::GdalMultiBand* d,
                         const unsigned int version);
}

GEOCAL_EXPORT_KEY(GdalMultiBand);
