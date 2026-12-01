#include "air_mspi_igc.h"
#include <memory>
#include "air_mspi_time_table.h"
#include "mspi_config_file.h"
#include "mspi_camera.h"
#include "did_datum.h"
#include "simple_dem.h"
#include "usgs_dem.h"
#include "srtm_90m_dem.h"
#include "geocal_serialize_support.h"
#include "ostream_pad.h"

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void AirMspiIgc::serialize(Archive& ar,
                           [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(WithParameterNested);
  GEOCAL_BASE(AirMspiIgc, WithParameterNested);
  ar& GEOCAL_BASE_OBJECT_NVP(IpiImageGroundConnection) &
      GEOCAL_BASE_OBJECT_NVP(WithParameterNested) & GEOCAL_NVP_(gimbal);
}

GEOCAL_IMPLEMENT(AirMspiIgc);
#endif

//-----------------------------------------------------------------------
/// Constructor. This takes the master config file and uses it to
/// create a AirMspiIgc.
///
/// You can optionally add the base directory that file names in the
/// Master_config_file are relative to. The default is the current
/// directory.
//-----------------------------------------------------------------------

AirMspiIgc::AirMspiIgc(const std::string& Master_config_file,
                       const std::string& Orbit_file_name,
                       const std::string& L1b1_file_name,
                       const std::string& Swath_to_use,
                       const std::string& Base_directory,
                       const std::string& Title, int Tile_number_line,
                       int Tile_number_sample, unsigned int Number_tile)
{
  MspiConfigFile c(Master_config_file);
  // Get camera set up
  std::string fname = c.value<std::string>("initial_camera_model");
  if(fname[0] != '/')
    fname = Base_directory + "/" + fname;
  std::string extra_config;
  if(c.have_key("extra_initial_camera_model")) {
    extra_config = c.value<std::string>("extra_initial_camera_model");
    if(extra_config[0] != '/')
      extra_config = Base_directory + "/" + extra_config;
  }
  std::shared_ptr<MspiCamera> cam =
      std::make_shared<MspiCamera>(fname, extra_config);
  gimbal_ = std::make_shared<MspiGimbal>(fname, extra_config);

  // Get orbit set up
  // Not sure if we still need the "static gimbal", but we don't
  // currently support this. So check, and issue an error if this is
  // requested. We can modify the code to support this if needed.
  if(c.value<bool>("use_static_gimbal"))
    throw Exception("We don't currently support static gimbals");
  std::shared_ptr<AirMspiOrbit> orb =
      std::make_shared<AirMspiOrbit>(Orbit_file_name, gimbal_);

  // Get DEM set up
  std::shared_ptr<Dem> dem;
  double dem_resolution;
  if(c.value<std::string>("terrain_dem_type") == "usgs") {
    std::shared_ptr<Datum> datum(
        new DidDatum(c.value<std::string>("MSL_DATA")));
    dem = std::make_shared<UsgsDem>(c.value<std::string>("USGSDATA"), true,
                                    datum);
    dem_resolution = 10.0;
  } else if(c.value<std::string>("terrain_dem_type") == "srtm_90m") {
    std::shared_ptr<Datum> datum(
        new DidDatum(c.value<std::string>("MSL_DATA")));
    dem = std::make_shared<Srtm90mDem>(c.value<std::string>("USGSDATA"), true,
                                       datum);
    dem_resolution = 90.0;
  } else {
    double h =
        (c.have_key("simple_dem_height") ? c.value<double>("simple_dem_height")
                                         : 0);
    dem = std::make_shared<SimpleDem>(h);
    dem_resolution = 10.0;
  }

  // Get the time table and L1B1 data.
  std::shared_ptr<AirMspiTimeTable> tt =
      std::make_shared<AirMspiTimeTable>(L1b1_file_name, Swath_to_use);
  Time tmin = std::max(orb->min_time(), tt->min_time());
  Time tmax = std::min(orb->max_time(), tt->max_time());
  int band = cam->band_number(tt->l1b1_file()->row_number_to_use());

  std::shared_ptr<RasterImage> img(new AirMspiL1b1(
      tt->l1b1_file(), Tile_number_line, Tile_number_sample, Number_tile));

  // Ready now to initialize ipi and Igc
  std::shared_ptr<Ipi> ipi(new Ipi(orb, cam, band, tmin, tmax, tt));
  initialize(ipi, dem, img, Title, dem_resolution);
  add_object(cam);
  add_object(gimbal_);
  add_object(orb);
}

//-----------------------------------------------------------------------
/// Constructor. This variation of the constructor directly takes the
/// information needed to construct the object, rather than reading
/// this from the master configuration file.
///
/// If Orb is an AirMspiOrbit, its gimbal is set to Gim, so the orbit
/// uses the gimbal whose parameters this object has.
//-----------------------------------------------------------------------

AirMspiIgc::AirMspiIgc(const std::shared_ptr<Orbit>& Orb,
                       const std::shared_ptr<MspiCamera>& Cam,
                       const std::shared_ptr<MspiGimbal>& Gim,
                       const std::shared_ptr<Dem>& Dem,
                       const std::string& L1b1_file_name, int Min_l1b1_line,
                       int Max_l1b1_line, const std::string& Swath_to_use,
                       const std::string& Title, int Dem_resolution,
                       int Tile_number_line, int Tile_number_sample,
                       unsigned int Number_tile)
  : gimbal_(Gim)
{
  // The orbit uses the gimbal we have (finding 139: an AirMspiOrbit
  // kept the gimbal it was made with, while the parameters were Gim's)
  std::shared_ptr<AirMspiOrbit> aorb =
      std::dynamic_pointer_cast<AirMspiOrbit>(Orb);
  if(aorb && Gim)
    aorb->gimbal(Gim);
  std::shared_ptr<AirMspiTimeTable> tt = std::make_shared<AirMspiTimeTable>(
      L1b1_file_name, Swath_to_use, Min_l1b1_line, Max_l1b1_line);
  std::shared_ptr<RasterImage> img(new AirMspiL1b1(
      tt->l1b1_file(), Tile_number_line, Tile_number_sample, Number_tile));
  Time tmin = std::max(Orb->min_time(), tt->min_time());
  Time tmax = std::min(Orb->max_time(), tt->max_time());
  int bandn = Cam->band_number(tt->l1b1_file()->row_number_to_use());
  std::shared_ptr<Ipi> ipi(new Ipi(Orb, Cam, bandn, tmin, tmax, tt));
  initialize(ipi, Dem, img, Title, Dem_resolution);
  add_object(Cam);
  add_object(gimbal_);
  add_object(Orb);
}

//-----------------------------------------------------------------------
/// Set band that we are using.
//-----------------------------------------------------------------------

void AirMspiIgc::band(int B)
{
  std::shared_ptr<AirMspiTimeTable> tt = time_table();
  if(!tt)
    throw Exception("AirMspiIgc's time table isn't an AirMspiTimeTable");
  range_check(B, 0, camera()->number_band());
  int rind = tt->l1b1_file()->row_number_to_row_index(camera()->row_number(B));
  // The row's time table, number of lines and image (finding 139: only
  // the image's row changed). The file and time table change in
  // place, the image is made again for the new size.
  tt->row_index_to_use(rind);
  std::shared_ptr<AirMspiL1b1> img_old =
      std::dynamic_pointer_cast<AirMspiL1b1>(image());
  if(img_old && img_old->l1b1_file() == tt->l1b1_file())
    image(std::make_shared<AirMspiL1b1>(tt->l1b1_file()));
  ipi()->time_range(std::max(orbit()->min_time(), tt->min_time()),
                    std::min(orbit()->max_time(), tt->max_time()));
  ipi()->band(B);
}

void AirMspiIgc::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "AirMspiIgc:\n";
  IpiImageGroundConnection::print(opad);
  opad.strict_sync();
}
