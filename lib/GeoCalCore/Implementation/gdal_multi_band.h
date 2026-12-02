#ifndef GDAL_MULTI_BAND_H
#define GDAL_MULTI_BAND_H
#include "raster_image_multi_band_variable.h"
#include "gdal_raster_image.h"
#include "geocal_gdal.h"

namespace GeoCal {
/****************************************************************//**
  This is a set of Gdal RasterImages, one for each band.
*******************************************************************/

class GdalMultiBand : public RasterImageMultiBandVariable {
public:
  GdalMultiBand(const std::string& Fname, int Number_tile = 4,
		int Tile_number_line = -1, int Tile_number_sample = -1);
  GdalMultiBand(const std::string& Fname, int Number_tile,
		const std::string& Allowed_drivers,
		const std::string& Open_options="", const std::string& Sibling_files="",
		int Tile_number_line = -1, int Tile_number_sample = -1);
  GdalMultiBand(const std::string& Fname,
		const std::string& Driver_name,
		const GdalRasterImage& Source,
		const std::string& Options = "", 
		bool Log_progress = false,
		int Number_tile = 4,
		int Tile_number_line = -1, int Tile_number_sample = -1);
  GdalMultiBand(const std::string& Fname,
		const std::string& Driver_name,
		const GdalMultiBand& Source,
		const std::string& Options = "", 
		bool Log_progress = false,
		int Number_tile = 4,
		int Tile_number_line = -1, int Tile_number_sample = -1);
  GdalMultiBand(const std::string& Fname, const std::string& 
		Driver_name, int Number_line, int Number_sample,
		int Number_band,
		int Dt, const std::string& Options="", 
		int Number_tile = 4,
		int Tile_number_line = -1, int Tile_number_sample = -1);
  GdalMultiBand(const boost::shared_ptr<GdalRasterImage>& First_band,
		int Number_tile, int Tile_number_line, int Tile_number_sample);
  virtual ~GdalMultiBand() {}
  void set_rpc(const Rpc& R) { gdal_rpc(*open_data_set(), R); }
  void set_map_info(const MapInfo& M) { gdal_map_info(*open_data_set(), M); }
  static void save(const std::string& Oname, 
		   const std::string& Driver,
		   const RasterImageMultiBand& d,
		   bool Log_progress = false,
		   int Dt = GDT_Byte,
		   const std::string& Options="");
  void flush() const;
  void close() const;

//-----------------------------------------------------------------------
/// RasterImage, cast to GdalRasterImage.
//-----------------------------------------------------------------------
  boost::shared_ptr<GdalRasterImage> gdal_raster_image(int band) const
  { return 
      boost::dynamic_pointer_cast<GdalRasterImage>(raster_image_ptr(band)); }

//-----------------------------------------------------------------------
/// The underlying dataset object.
//-----------------------------------------------------------------------

  const boost::shared_ptr<GDALDataset>& data_set() const {return gd;}
  virtual void print(std::ostream& Os) const;
  
private:
  // Mutable so close() (const for compatibility) can release it.
  mutable boost::shared_ptr<GDALDataset> gd;
  const boost::shared_ptr<GDALDataset>& open_data_set() const
  {
    if(!gd)
      throw Exception("GdalMultiBand file is already closed");
    return gd;
  }
  friend class boost::serialization::access;
  template<class Archive>
  void serialize(Archive & ar, const unsigned int version);
};
}

// As GdalRasterImage: there is no default constructor, so the archive
// holds the constructor arguments (the file, from the first band).
namespace boost { namespace serialization {
template<class Archive> 
void save_construct_data(Archive & ar, const GeoCal::GdalMultiBand* d, 
			 const unsigned int version);
template<class Archive>
void load_construct_data(Archive & ar, GeoCal::GdalMultiBand* d,
			 const unsigned int version);
  }
}

GEOCAL_EXPORT_KEY(GdalMultiBand);
#endif

