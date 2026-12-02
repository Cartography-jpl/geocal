#include "geocal_gdal.h"
#include "locale_number.h"
#include <charconv>
#include "ogr_coordinate.h"
#include "planet_coordinate.h"
#include "simple_dem.h"
#include <gdal_priv.h>
#include <boost/lexical_cast.hpp>
#include <algorithm>
using namespace GeoCal;

//-----------------------------------------------------------------------
/// File names. This can contain zero or more files (zero for instance
/// for a virtual dataset).
//-----------------------------------------------------------------------

std::vector<std::string> GdalBase::file_names() const
{
// This uses newer features of GDAL than we want to depend on.
//   GDALDataset& ds = const_cast<GDALDataset&>(*data_set());
//   char **flist =  ds.GetFileList();
//   std::vector<std::string> res;
//   for(char **f = flist; f != 0; ++f)
//     res.push_back(std::string(*f));
//   CSLDestroy(flist);
//   return res;
  return fnames_;
}

//-----------------------------------------------------------------------
/// Get a list of metadata keys for a given domain.
//-----------------------------------------------------------------------

std::vector<std::string> GdalBase::metadata_list(const std::string& Domain) const
{
  if(is_closed())
    throw Exception("File has already been closed");
  std::vector<std::string> res;
  auto md = data_set()->GetMetadata(Domain.c_str());
  if(md) {
    for(auto i = md; *i != 0; ++i) {
      std::string t(*i);
      // Skip value that end in "=", this is metadata with no actual
      // value.
      if(*t.rbegin() != '=')
	res.push_back(t.substr(0, t.find("=")));
    }
  }
  return res;
}

  //-----------------------------------------------------------------------
/// Print to stream.
//-----------------------------------------------------------------------

void GdalBase::print(std::ostream& Os) const 
{
  Os << "Gdal file, files (";
  std::vector<std::string> fn = file_names();
  for(std::vector<std::string>::size_type i = 0; i < fn.size(); ++i) {
    Os << fn[i];
    if(i < fn.size() - 1)
      Os << ", ";
  }
  Os << ")\n";
}

//-----------------------------------------------------------------------
/// Return linear units name.
//-----------------------------------------------------------------------

std::string GdalBase::linear_unit_name() const
{
  if(!has_map_info())
    throw Exception("Attempt to read map_info() data from a GDAL file without map_info()");
  OGRSpatialReference ogr(data_set_->GetProjectionRef());
  const char* nm;
  ogr.GetLinearUnits(&nm);
  return nm;
}

//-----------------------------------------------------------------------
/// Return linear units scale, which is the factor needed to multiple
/// linear distance by to get meters.
//-----------------------------------------------------------------------

double GdalBase::linear_unit_scale() const 
{   
  if(!has_map_info())
    throw Exception("Attempt to read map_info() data from a GDAL file without map_info()");
  OGRSpatialReference ogr(data_set_->GetProjectionRef());
  return ogr.GetLinearUnits(); 
}

//-----------------------------------------------------------------------
/// Read the MapInfo for the file. An exception is thrown if there
/// isn't map projection information in the file or if it is an
/// unsupported map projection. 
//-----------------------------------------------------------------------

MapInfo GdalBase::map_info() const
{
  if(!has_map_info())
    throw Exception("Attempt to read map_info() data from a GDAL file without map_info()");
  // Read in the coordinate system. Because it is so common, we handle
  // a Geographic coordinate system based on WGS84 as special and use
  // the GeodeticConverter. Otherwise, we use a more generic 
  // OgrCoordinateConverter.
  boost::shared_ptr<CoordinateConverter> coor_conv;
  boost::shared_ptr<OGRSpatialReference> 
    ogr(new OGRSpatialReference(data_set_->GetProjectionRef()));
#if(GDAL_VERSION_MAJOR >= 3)
  ogr->SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
#endif  
  OGRSpatialReference sr_wgs84;
  int status = sr_wgs84.SetWellKnownGeogCS("WGS84");
  if(status != OGRERR_NONE)
    throw Exception("Call to SetWellKnownGeogCS failed");
#if(GDAL_VERSION_MAJOR >= 3)
  sr_wgs84.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
#endif  
  // Treat WGS-84 as special
  if(sr_wgs84.IsSame(ogr.get()))
    coor_conv.reset(new GeodeticConverter());
  // Next, look for Planetocentric
  if(!coor_conv && ogr->IsGeographic()) {
    std::string nm = ogr->GetAttrValue("GEOGCS");
    if(nm.size() > 4 && nm.substr(0, 4) == "GCS_") {
      std::string pname = nm.substr(4);
      try {
	int naif_code = SpiceHelper::name_to_body(pname);
	coor_conv.reset(new PlanetocentricConverter(naif_code));
      } catch(const Exception& e) {
	// Don't worry about exceptions, we just fall through to using
	// Ogr
      }
    }
  }
  // Then fall back to a generic Ogr
  if(!coor_conv)
    coor_conv.reset(new OgrCoordinateConverter(boost::shared_ptr<OgrWrapper>
						 (new OgrWrapper(ogr))));

  // Note that Geotiff there are two ways the parameters are
  // specified, point or area. GDAL already handles this, so we don't
  // need anything special here (so the fact code to handle this isn't
  // here is *not* an error).

  blitz::Array<double, 1> param(6);
  status = data_set_->GetGeoTransform(param.data());
  if(status ==CE_Failure)
    throw Exception("Call to GetGeoTransform failed");
  boost::array<index, 2> size = 
    {{const_cast<GDALRasterBand&>(raster_band()).GetYSize(),
      const_cast<GDALRasterBand&>(raster_band()).GetXSize()}};
  // Now, read if the data is point or area. Note that other than the
  // metadata information the mapinfo is the same (so same param and
  // size). But we need to record information about if the original
  // data as pixel is point or pixel is area.
  bool is_point = false;
  if(has_metadata("AREA_OR_POINT") &&
     metadata<std::string>("AREA_OR_POINT") == "Point")
    is_point = true;
  MapInfo res(coor_conv, param, size[1], size[0], is_point);
  return res;
}

//-----------------------------------------------------------------------
/// Set MapInfo for the file.
//-----------------------------------------------------------------------

void GeoCal::gdal_map_info(GDALDataset& D, const MapInfo& M)
{
  if(M.number_x_pixel() != D.GetRasterXSize())
    throw Exception("Map info number_x_pixel doesn't match the number of samples");
  if(M.number_y_pixel() != D.GetRasterYSize())
    throw Exception("Map info number_y_pixel doesn't match the number of lines");
  OGRSpatialReference ogr;
  if(dynamic_cast<const GeodeticConverter*>(&M.coordinate_converter())) {
    int status = ogr.SetWellKnownGeogCS("WGS84");
    if(status != OGRERR_NONE)
      throw Exception("Call to SetWellKnownGeogCS failed");
  } else if(dynamic_cast<const Geodetic360Converter*>(&M.coordinate_converter())) {
    int status = ogr.SetWellKnownGeogCS("WGS84");
    if(status != OGRERR_NONE)
      throw Exception("Call to SetWellKnownGeogCS failed");
  } else if(const PlanetocentricConverter* conv = dynamic_cast<const PlanetocentricConverter*>(&M.coordinate_converter())) {
    std::string name = PlanetConstant::name(conv->naif_code());
    std::string gcs_name = "GCS_" + name;
    std::string datum_name = "D_" + name;
    std::string pcs_name = "Equirectangular " + name;
    // Not sure how we indicate planetocentric instead of planetodetic
    int status = ogr.SetGeogCS(gcs_name.c_str(), datum_name.c_str(),
			       name.c_str(),
			       PlanetConstant::a(conv->naif_code()),
			       // SetGeogCS takes the inverse flattening
			       // (bug hunt finding 121: it was given the
			       // flattening, PROJ refused the ellipsoid
			       // and the file got no projection).
			       PlanetConstant::inverse_flattening(conv->naif_code()),
			       "Reference_Meridian");
    if(status != OGRERR_NONE)
      throw Exception("SetGeogCS failed");
    // status = ogr.setProjCs(pcs_name);
    // if(status ==CE_Failure)
    //   throw Exception("SetProjCs failed");
    // status = ogr.SetProjection("Equirectangular");
    // if(status ==CE_Failure)
    //   throw Exception("SetProjection failed");
    // status = ogr.setProjParm("latitude_of_origin", 0);
    // if(status ==CE_Failure)
    //   throw Exception("setProjParm failed");
    // status = ogr.setProjParm("central_meridian", 0);
    // if(status ==CE_Failure)
    //   throw Exception("setProjParm failed");
    // status = ogr.setProjParm("standard_parallel_1", 0);
    // if(status ==CE_Failure)
    //   throw Exception("setProjParm failed");
    // status = ogr.setProjParm("false_easting", 0);
    // if(status ==CE_Failure)
    //   throw Exception("setProjParm failed");
    // status = ogr.setProjParm("false_northing", 0);
    // if(status ==CE_Failure)
    //   throw Exception("setProjParm failed");
    // status = ogr.SetTargetLinearUnits("PROJCS", "SRS_UL_METER", 1.0
    //std::cerr << "Warning, skipping Planetocentric map info writing because we don't currently support this.";
  } else if(const OgrCoordinateConverter* ogrconv =
      dynamic_cast<const OgrCoordinateConverter*>(&M.coordinate_converter()))
    ogr = ogrconv->ogr().ogr();
  else
    throw Exception("Unrecognized coordinate converter in MapInfo");
  char* d = 0;
  ogr.exportToWkt(&d);
  // An empty WKT would write a file with no projection and no error.
  std::string wkt = (d ? d : "");
  CPLFree(d);
  if(wkt.empty())
    throw Exception("Can't write the coordinate system of the MapInfo to the "
		    "GDAL file (no WKT for it)");
  int status = D.SetProjection(wkt.c_str());
  if(status ==CE_Failure)
    throw Exception("SetProjection failed");
  status = D.SetGeoTransform(M.transform().data());
  if(status ==CE_Failure)
    throw Exception("SetGeoTransform failed");
  // Set pixel is point/area for data.
  if(M.is_point())
    D.SetMetadataItem("AREA_OR_POINT", "Point", "");
}


//-----------------------------------------------------------------------
/// Register GDAL drivers once. Not normally directly called by the
/// user, this is an internal function.
//-----------------------------------------------------------------------

void GdalRegister::gdal_register()
{
  static bool registered = false;
  if(!registered) {
    GDALAllRegister();
    // Silence printing out error information. Note for debugging a
    // specific problem it can be useful to turn this silencing off, although we
    // generally don't want GDAL printing errors and warninings
    if(true)
      CPLSetErrorHandler(CPLQuietErrorHandler);
    registered = true;
  }
}

/** \defgroup Gdal Gdal support routines **/
//-----------------------------------------------------------------------
/// \ingroup Gdal
///
/// Utility function to use GDALOpenEx to open a file for
/// reading. This can be useful for some special cases (e.g.,
/// specifying a list of allowed drivers). We only support reading
/// here, because the existing create function should already have the
/// functionality needed.
///
/// Can optionally supply a list of drivers, open options, and
/// sibling files (see GDALOpenEx for details of this). These are
/// passed as single strings, with different values seperated by " ".
///
/// With Update and no Allowed_drivers, a `*.img` file can fail to
/// open with GDAL 3.13 and later: GDAL's MiraMonRaster driver, tried
/// before ENVI, claims `.img` names and refuses update access, and GDAL
/// doesn't go on to ENVI. This is a GDAL problem, which we don't work
/// around here. Pass the driver (e.g. Allowed_drivers "ENVI"), or set
/// GDAL_SKIP=MiraMonRaster.
//-----------------------------------------------------------------------

boost::shared_ptr<GDALDataset> GeoCal::gdal_openex(const std::string& Fname,
    bool Update, const std::string& Allowed_drivers, const std::string& Open_options,
    const std::string& Sibling_files)
{
  size_t start = 0;
  std::vector<std::string> opt1_str;
  std::vector<char*> opt1;
  std::string options1 = Allowed_drivers;
  opt1_str.reserve(options1.length() + 1); // Keep c_str() pointers valid
  for(size_t i = 0; i < options1.length(); ++i)
    if(options1[i] == ' ') {
      opt1_str.push_back(options1.substr(start, i - start));
      opt1.push_back(const_cast<char*>(opt1_str.back().c_str()));
      while(options1[i] == ' ' && i < options1.length())
	++i;
      start = i;
    }
  if(start + 1 < options1.length()) {
    opt1_str.push_back(options1.substr(start));
    opt1.push_back(const_cast<char*>(opt1_str.back().c_str()));
  }
  opt1.push_back(0);
  
  start = 0;
  std::vector<std::string> opt2_str;
  std::vector<char*> opt2;
  std::string options2 = Open_options;
  opt2_str.reserve(options2.length() + 1); // Keep c_str() pointers valid
  for(size_t i = 0; i < options2.length(); ++i)
    if(options2[i] == ' ') {
      opt2_str.push_back(options2.substr(start, i - start));
      opt2.push_back(const_cast<char*>(opt2_str.back().c_str()));
      while(options2[i] == ' ' && i < options2.length())
	++i;
      start = i;
    }
  if(start + 1 < options2.length()) {
    opt2_str.push_back(options2.substr(start));
    opt2.push_back(const_cast<char*>(opt2_str.back().c_str()));
  }
  opt2.push_back(0);

  start = 0;
  std::vector<std::string> opt3_str;
  std::vector<char*> opt3;
  std::string options3 = Sibling_files;
  opt3_str.reserve(options3.length() + 1); // Keep c_str() pointers valid
  for(size_t i = 0; i < options3.length(); ++i)
    if(options3[i] == ' ') {
      opt3_str.push_back(options3.substr(start, i - start));
      opt3.push_back(const_cast<char*>(opt3_str.back().c_str()));
      while(options3[i] == ' ' && i < options3.length())
	++i;
      start = i;
    }
  if(start + 3 < options3.length()) {
    opt3_str.push_back(options3.substr(start));
    opt3.push_back(const_cast<char*>(opt3_str.back().c_str()));
  }
  opt3.push_back(0);
  boost::shared_ptr<GDALDataset> data_set((GDALDataset *) GDALOpenEx(Fname.c_str(), (Update ? GA_Update : GA_ReadOnly),
  // An empty (but non-null) list of allowed drivers means no driver is
  // allowed, so pass null for an empty list.
       (opt1.size() > 1 ? opt1.data() : nullptr),
       (opt2.size() > 1 ? opt2.data() : nullptr),
       (opt3.size() > 1 ? opt3.data() : nullptr)));
  // With Update and no Allowed_drivers, a `*.img` file can fail here
  // because of GDAL's MiraMonRaster driver (see the comment above).
  if(!data_set.get())
    throw Exception("Trouble opening file " + Fname);
  return data_set;
}

//-----------------------------------------------------------------------
/// \ingroup Gdal
/// Utility function to return the type of a raster band.
//-----------------------------------------------------------------------

GDALDataType GeoCal::gdal_band_type(const std::string& Fname, int Band_id)
{
  GdalRegister::gdal_register();
  boost::scoped_ptr<GDALDataset> data_set((GDALDataset *) GDALOpen(Fname.c_str(), GA_ReadOnly ));
  if(!data_set.get()) {
    Exception e;
    e << "Opening GDAL file " << Fname << " to get band type failed";
    throw e;
  }
  range_check(Band_id, 1, data_set->GetRasterCount() + 1);
  return data_set->GetRasterBand(Band_id)->GetRasterDataType();
}

//-----------------------------------------------------------------------
/// \ingroup Gdal
/// Utility function to return the driver type used for a file.
//-----------------------------------------------------------------------

std::string GeoCal::gdal_driver_name(const std::string& Fname)
{
  GdalRegister::gdal_register();
  boost::scoped_ptr<GDALDataset> data_set((GDALDataset *) GDALOpen(Fname.c_str(), GA_ReadOnly ));
  if(!data_set.get()) {
    Exception e;
    e << "Opening GDAL file " << Fname << " to get driver type failed";
    throw e;
  }
  return GDALGetDriverShortName(data_set->GetDriver());
}

//-----------------------------------------------------------------------
/// \ingroup Gdal
/// Utility function that returns true if the file contains projection
/// information, and false otherwise.
//-----------------------------------------------------------------------

bool GeoCal::gdal_has_map_info(const std::string& Fname)
{
  GdalRegister::gdal_register();
  boost::scoped_ptr<GDALDataset> data_set((GDALDataset *) GDALOpen(Fname.c_str(), GA_ReadOnly ));
  if(!data_set.get()) {
    Exception e;
    e << "Opening GDAL file " << Fname << " to get map info failed";
    throw e;
  }
  if(!data_set->GetProjectionRef() ||
     std::string(data_set->GetProjectionRef()) =="")
    return false;
  double param[6];
  if(data_set->GetGeoTransform(param) ==CE_Failure)
    return false;
  // Sometimes we have some map info, but not enough to set up the 
  // full map (for example, a projection of "unknown" type). In that
  // case, say we don't have map info.
       //  try {
    boost::shared_ptr<OGRSpatialReference> 
      ogr(new OGRSpatialReference(data_set->GetProjectionRef()));
    boost::shared_ptr<OgrWrapper> ogr_wrap(new OgrWrapper(ogr));
    return true;
  // } catch(...) {
  // }
  return false;
}

//-----------------------------------------------------------------------
/// Returns true if the file contains projection information, and
/// false otherwise.
//-----------------------------------------------------------------------

bool GdalBase::has_map_info() const
{
  if(!data_set_->GetProjectionRef() ||
     std::string(data_set_->GetProjectionRef()) =="")
    return false;
  double param[6];
  if(data_set_->GetGeoTransform(param) ==CE_Failure)
    return false;
  // Sometimes we have some map info, but not enough to set up the 
  // full map (for example, a projection of "unknown" type). In that
  // case, say we don't have map info.
  try {
    boost::shared_ptr<OGRSpatialReference> 
      ogr(new OGRSpatialReference(data_set_->GetProjectionRef()));
    boost::shared_ptr<OgrWrapper> ogr_wrap(new OgrWrapper(ogr));
    return true;
  } catch(...) {
  }
  return false;
}

//-----------------------------------------------------------------------
/// \ingroup Gdal
/// Utility to create a new file. This is a thin wrapper around
/// the GDAL library that gets the requested driver and creates the
/// file with the given options. 
///
/// Because the option interface of GDAL is a bit awkward to use, we
/// supply an interface that takes a single string, with the options
/// separated by " ", so for example for a TIFF file we might have
/// "TILED=YES BLOCKXSIZE=1024 BLOCKYSIZE=1024"
//-----------------------------------------------------------------------
boost::shared_ptr<GDALDataset> 
GeoCal::gdal_create_dataset(const std::string& Fname, 
			    const std::string& Driver_name, int Number_line, 
			    int Number_sample, int Number_band,
			    GDALDataType Dt, const std::string& Options)
{
  GdalRegister::gdal_register();
  GDALDriver* driver = (GDALDriver*) GDALGetDriverByName(Driver_name.c_str());
  if(!driver)
    throw Exception("Can't find GDAL driver " + Driver_name);
  std::vector<std::string> opt_str;
  std::vector<char*> opt;
  size_t start = 0;
  std::string options = Options;
  opt_str.reserve(options.length() + 1); // Keep c_str() pointers valid
  for(size_t i = 0; i < options.length(); ++i)
    if(options[i] == ' ') {
      opt_str.push_back(options.substr(start, i - start));
      opt.push_back(const_cast<char*>(opt_str.back().c_str()));
      while(options[i] == ' ' && i < options.length())
	++i;
      start = i;
    }
  if(start + 1 < options.length()) {
    opt_str.push_back(options.substr(start));
    opt.push_back(const_cast<char*>(opt_str.back().c_str()));
  }
  opt.push_back(0);
  boost::shared_ptr<GDALDataset> data_set(
		    driver->Create(Fname.c_str(), Number_sample,
		    Number_line, Number_band, Dt, opt.data()));
  if(!data_set.get()) {
    Exception e;
    e << "Creating GDAL file " << Fname << " failed";
    throw e;
  }
  return data_set;
}

//-----------------------------------------------------------------------
/// \ingroup Gdal
/// Utility to create a new file. This is a thin wrapper around
/// the GDAL library that gets the requested driver and creates the
/// file with the given options. 
///
/// This uses the "CreateCopy" command rather than "Create", and takes
/// an existing GDALDataset. There are some drivers that only have
/// certain features available when using "CreateCopy" vs. "Create",
/// e.g., the statistics calculation for a Erdas HFA driver. Other
/// write once drivers only implement a "CreateCopy" without
/// implementing "Create", e.g., the JPEG driver. If you don't already
/// have an existing GDAL file it is often useful to use the "MEM"
/// driver that creates a file in memory only, this can then be used
/// to do a CreateCopy.
///
/// Because the option interface of GDAL is a bit awkward to use, we
/// supply an interface that takes a single string, with the options
/// separated by " ", so for example for a TIFF file we might have
/// "TILED=YES BLOCKXSIZE=1024 BLOCKYSIZE=1024"
//-----------------------------------------------------------------------
boost::shared_ptr<GDALDataset> 
GeoCal::gdal_create_copy(const std::string& Fname, 
			 const std::string& Driver_name, 
			 const GDALDataset& Source_dataset,
			 const std::string& Options,
			 bool Log_progress)
{
  GdalRegister::gdal_register();
  GDALDriver* driver = (GDALDriver*) GDALGetDriverByName(Driver_name.c_str());
  if(!driver)
    throw Exception("Can't find GDAL driver " + Driver_name);
  std::vector<std::string> opt_str;
  std::vector<char*> opt;
  size_t start = 0;
  std::string options = Options;
  opt_str.reserve(options.length() + 1); // Keep c_str() pointers valid
  for(size_t i = 0; i < options.length(); ++i)
    if(options[i] == ' ') {
      opt_str.push_back(options.substr(start, i - start));
      opt.push_back(const_cast<char*>(opt_str.back().c_str()));
      while(options[i] == ' ' && i < options.length())
	++i;
      start = i;
    }
  if(start + 1 < options.length()) {
    opt_str.push_back(options.substr(start));
    opt.push_back(const_cast<char*>(opt_str.back().c_str()));
  }
  opt.push_back(0);
  GDALProgressFunc progress = GDALDummyProgress;
  if(Log_progress)
    progress = GDALTermProgress;
  boost::shared_ptr<GDALDataset> 
    data_set(driver->CreateCopy(Fname.c_str(), 
				const_cast<GDALDataset*>(&Source_dataset),
				0, opt.data(), progress, 0));
  if(!data_set.get()) {
    Exception e;
    e << "CreatCopy for GDAL file " << Fname << " failed";
    throw e;
  }
  return data_set;
}

//-----------------------------------------------------------------------
/// \ingroup Gdal
/// Utility to create a new Erdas file. 
///
/// This is similar to gdal_create_copy, except we also create the
/// statistics and image pyramid used by Erdas to view a file. Note
/// that often there is a "fill value" such as 0 which should be
/// excluded from the statistics calculation. If that is the case,
/// then the input Source_dataset should have had SetNoDataValue
/// called on each of the bands to set this value.
///
/// This function is more expensive to call than just to do a
/// gdal_create_copy to an erdas file. We 1) calculate statistics, 2)
/// calculate an image pyramid, 3) store the data compressed.  If you
/// don't want these additional features, you shouldn't call this
/// function - instead just call gdal_create_dataset or
/// gdal_create_copy. 
//-----------------------------------------------------------------------
boost::shared_ptr<GDALDataset> 
GeoCal::gdal_create_erdas(const std::string& Fname, 
			  const GDALDataset& Source_dataset,
			  bool Log_progress)
{
  boost::shared_ptr<GDALDataset> d = 
    gdal_create_copy(Fname.c_str(), "hfa", Source_dataset,
		     "STATISTICS=YES COMPRESSED=YES", Log_progress);
  int xblocksize, yblocksize;
  d->GetRasterBand(1)->GetBlockSize(&xblocksize, &yblocksize);
  // Erdas wants image pyramids down to a single block
  std::vector<int> olist;
  for(int i = 2; 
      d->GetRasterXSize() / i > xblocksize && 
	d->GetRasterYSize() / i > yblocksize; i *= 2)
    olist.push_back(i);
  GDALProgressFunc progress = GDALDummyProgress;
  if(Log_progress)
    progress = GDALTermProgress;
  d->BuildOverviews("NEAREST", olist.size(), olist.data(), 0, 0, 
		    progress, 0);
  return d;
}

//-----------------------------------------------------------------------
/// \ingroup Gdal
/// This reads in the Rpc for the given file.
//-----------------------------------------------------------------------

Rpc GeoCal::gdal_rpc(const std::string& Fname)
{
  GdalRegister::gdal_register();
  boost::scoped_ptr<GDALDataset> data_set((GDALDataset *) GDALOpen(Fname.c_str(), GA_ReadOnly ));
  if(!data_set.get()) {
    Exception e;
    e << "Opening GDAL file " << Fname << " to get RPC failed";
    throw e;
  }
  return gdal_rpc(*data_set);
}

//-----------------------------------------------------------------------
/// \ingroup Gdal
/// Indicates if we have RPC metadata.
//-----------------------------------------------------------------------

bool GeoCal::gdal_has_rpc(const GDALDataset& D)
{
  if(const_cast<GDALDataset&>(D).GetMetadataItem("RPC_HEIGHT_OFF", ""))
    return true;
  if(const_cast<GDALDataset&>(D).GetMetadataItem("HEIGHT_OFF", "RPC"))
    return true;
  return false;
}

//-----------------------------------------------------------------------
/// \ingroup Gdal
/// This reads in the Rpc for the given data.
//-----------------------------------------------------------------------

Rpc GeoCal::gdal_rpc(const GDALDataset& D)
{
    Rpc res;
    if(const_cast<GDALDataset&>(D).GetMetadataItem("NITF_CETAG")) {
      if(gdal_metadata<std::string>(D, "NITF_CETAG") =="RPC00A")
	res.rpc_type = Rpc::RPC_A;
      else if(gdal_metadata<std::string>(D, "NITF_CETAG") =="RPC00B")
	res.rpc_type = Rpc::RPC_B;
      else
	throw Exception("Unrecognized NITF_CETAG value of '" + 
			gdal_metadata<std::string>(D, "NITF_CETAG") + "'");
    } else
      res.rpc_type = Rpc::RPC_B;

    // There are a few ways that the RPC might be encoded in the File.
    // Check first to see which way works with this data.
    if(const_cast<GDALDataset&>(D).GetMetadataItem("RPC_HEIGHT_OFF", "")) {
      if(const_cast<GDALDataset&>(D).GetMetadataItem("RPC_ERR_BIAS", ""))
	res.error_bias = gdal_metadata<double>(D, "RPC_ERR_BIAS");
      else
	res.error_bias = 0.0;
      if(const_cast<GDALDataset&>(D).GetMetadataItem("RPC_ERR_RAND", ""))
	res.error_random = gdal_metadata<double>(D, "RPC_ERR_RAND");
      else
	res.error_random = 0.0;
      res.height_offset = gdal_metadata<double>(D, "RPC_HEIGHT_OFF");
      res.height_scale = gdal_metadata<double>(D, "RPC_HEIGHT_SCALE");
      res.latitude_offset = gdal_metadata<double>(D, "RPC_LAT_OFF");
      res.latitude_scale = gdal_metadata<double>(D, "RPC_LAT_SCALE");
      res.longitude_offset = gdal_metadata<double>(D, "RPC_LONG_OFF");
      res.longitude_scale = gdal_metadata<double>(D, "RPC_LONG_SCALE");
      res.line_offset = gdal_metadata<double>(D, "RPC_LINE_OFF");
      res.line_scale = gdal_metadata<double>(D, "RPC_LINE_SCALE");
      res.sample_offset = gdal_metadata<double>(D, "RPC_SAMP_OFF");
      res.sample_scale = gdal_metadata<double>(D, "RPC_SAMP_SCALE");
      res.line_numerator = 
	gdal_metadata<boost::array<double, 20> >(D, "RPC_LINE_NUM_COEFF");
      res.line_denominator = 
	gdal_metadata<boost::array<double, 20> >(D, "RPC_LINE_DEN_COEFF");
      res.sample_numerator = 
	gdal_metadata<boost::array<double, 20> >(D, "RPC_SAMP_NUM_COEFF");
      res.sample_denominator = 
	gdal_metadata<boost::array<double, 20> >(D, "RPC_SAMP_DEN_COEFF");
    } else if(const_cast<GDALDataset&>(D).GetMetadataItem("HEIGHT_OFF", 
							  "RPC")) {
      if(const_cast<GDALDataset&>(D).GetMetadataItem("ERR_BIAS", "RPC"))
	res.error_bias = gdal_metadata<double>(D, "ERR_BIAS", "RPC");
      else
	res.error_bias = 0.0;
      if(const_cast<GDALDataset&>(D).GetMetadataItem("ERR_RAND", "RPC"))
	res.error_random = gdal_metadata<double>(D, "ERR_RAND", "RPC");
      else
	res.error_random = 0.0;
      res.height_offset = gdal_metadata<double>(D, "HEIGHT_OFF", "RPC");
      res.height_scale = gdal_metadata<double>(D, "HEIGHT_SCALE", "RPC");
      res.latitude_offset = gdal_metadata<double>(D, "LAT_OFF", "RPC");
      res.latitude_scale = gdal_metadata<double>(D, "LAT_SCALE", "RPC");
      res.longitude_offset = gdal_metadata<double>(D, "LONG_OFF", "RPC");
      res.longitude_scale = gdal_metadata<double>(D, "LONG_SCALE", "RPC");
      res.line_offset = gdal_metadata<double>(D, "LINE_OFF", "RPC");
      res.line_scale = gdal_metadata<double>(D, "LINE_SCALE", "RPC");
      res.sample_offset = gdal_metadata<double>(D, "SAMP_OFF", "RPC");
      res.sample_scale = gdal_metadata<double>(D, "SAMP_SCALE", "RPC");
      res.line_numerator = 
	gdal_metadata<boost::array<double, 20> >(D, "LINE_NUM_COEFF", "RPC");
      res.line_denominator = 
	gdal_metadata<boost::array<double, 20> >(D, "LINE_DEN_COEFF", "RPC");
      res.sample_numerator = 
	gdal_metadata<boost::array<double, 20> >(D, "SAMP_NUM_COEFF", "RPC");
      res.sample_denominator = 
	gdal_metadata<boost::array<double, 20> >(D, "SAMP_DEN_COEFF", "RPC");
      if(const_cast<GDALDataset&>(D).GetMetadataItem("NAIF_CODE", ""))
	res.naif_code(gdal_metadata<int>(D, "NAIF_CODE"));
    } else {
      throw MetadataMissing("Does not appear to be any RPC metadata in file");
    }
    return res;
}

// Couple of helper routines for formating rpc labels

// Shortest string that reads back as exactly x. (This used to be
// "%.4f", which lost precision for small scales.)
inline std::string to_s1(double x)
{
  char buf[64];
  std::to_chars_result r = std::to_chars(buf, buf + sizeof(buf), x);
  return std::string(buf, r.ptr);
}

inline std::string to_s2(double x)
{
  // Not snprintf, which follows the process's locale (a decimal comma).
  return c_format(x, 'e', 16);
}

//-----------------------------------------------------------------------
/// \ingroup Gdal
/// Throw if Status (what a GDAL write, FlushCache or Close returned)
/// is a failure, with GDAL's message and the file name. GDAL itself
/// only prints the error (a full disk, say), so without this a program
/// ended with status 0 and a damaged file (bug hunt finding 84).
//-----------------------------------------------------------------------

void GeoCal::gdal_check_write(CPLErr Status, const std::string& What,
			      const std::string& Fname)
{
  if(Status != CE_Failure && Status != CE_Fatal)
    return;
  Exception e;
  e << What << " failed for GDAL file " << Fname;
  const char* msg = CPLGetLastErrorMsg();
  if(msg && *msg)
    e << ": " << msg;
  throw e;
}

//-----------------------------------------------------------------------
/// \ingroup Gdal
/// Write a dataset's cached blocks to its file (FlushCache), throwing
/// if that fails.
//-----------------------------------------------------------------------

void GeoCal::gdal_flush_dataset(GDALDataset& D)
{
  // Some drivers report a failed write only as an error message, so
  // look at the last error too.
  CPLErrorReset();
#if GDAL_VERSION_NUM >= GDAL_COMPUTE_VERSION(3, 7, 0)
  CPLErr status = D.FlushCache();
#else
  D.FlushCache();
  CPLErr status = CE_None;
#endif
  gdal_check_write(std::max(status, CPLGetLastErrorType()), "Writing",
		   D.GetDescription());
}

//-----------------------------------------------------------------------
/// \ingroup Gdal
/// Drop our reference to a dataset (D is null afterwards). If it was
/// the last one and the dataset is open for update, it is closed here,
/// and a failure to write the file then (a driver writes its headers
/// and the rest of the data on close) throws, after D is released. A
/// dataset open read only, or still used elsewhere, is just released.
//-----------------------------------------------------------------------

void GeoCal::gdal_close_dataset(boost::shared_ptr<GDALDataset>& D)
{
  if(!D)
    return;
  CPLErr status = CE_None;
  std::string fname;
  if(D.use_count() == 1 && D->GetAccess() == GA_Update) {
    fname = D->GetDescription();
    CPLErrorReset();
#if GDAL_VERSION_NUM >= GDAL_COMPUTE_VERSION(3, 7, 0)
    status = D->Close();
#else
    D->FlushCache();
#endif
    status = std::max(status, CPLGetLastErrorType());
  }
  D.reset();
  gdal_check_write(status, "Closing", fname);
}

//-----------------------------------------------------------------------
/// \ingroup Gdal
/// This writes the Rpc for the given data.
//-----------------------------------------------------------------------

void GeoCal::gdal_rpc(GDALDataset& D, const Rpc& R)
{
  // Most drivers keep the RPC metadata only in the auxiliary .aux.xml
  // file (GDAL's PAM). With GDAL_PAM_ENABLED=NO that file isn't
  // written, and the RPC was lost with no error (bug hunt finding 89).
  // GTiff, COG, VICAR (the JPL plugin, in the label) and TileDB keep it
  // in the file, MEM and VRT in the dataset itself (every driver of
  // GDAL 3.13.3 that can create a file was checked with PAM off).
  if(!CPLTestBool(CPLGetConfigOption("GDAL_PAM_ENABLED", "YES"))) {
    std::string drv = (D.GetDriver() ? D.GetDriver()->GetDescription() : "");
    if(drv != "GTiff" && drv != "COG" && drv != "VICAR" && drv != "TileDB" &&
       drv != "MEM" && drv != "VRT") {
      Exception e;
      e << "Can't write an RPC to the " << (drv.empty() ? "unknown" : drv)
	<< " file " << D.GetDescription()
	<< " with GDAL_PAM_ENABLED=NO: this driver keeps the RPC only in the "
	<< ".aux.xml file, which GDAL then doesn't write. Use GTiff or "
	<< "VICAR, or enable GDAL's auxiliary files";
      throw e;
    }
  }
  if(R.rpc_type == Rpc::RPC_A)
    D.SetMetadataItem("NITF_CETAG", "RPC00A");
  else
    D.SetMetadataItem("NITF_CETAG", "RPC00B");
  int naif_code = CoordinateConverter::EARTH_NAIF_CODE;
  if(R.coordinate_converter)
    naif_code = R.coordinate_converter->naif_code();
  if(naif_code != CoordinateConverter::EARTH_NAIF_CODE)
    D.SetMetadataItem("NAIF_CODE", boost::lexical_cast<std::string>(naif_code).c_str());
  D.SetMetadataItem("ERR_BIAS", to_s1(R.error_bias).c_str(), "RPC");
  D.SetMetadataItem("ERR_RAND", to_s1(R.error_random).c_str(), "RPC");
  D.SetMetadataItem("HEIGHT_OFF", to_s1(R.height_offset).c_str(), "RPC");
  D.SetMetadataItem("HEIGHT_SCALE", to_s1(R.height_scale).c_str(), "RPC");
  D.SetMetadataItem("LAT_OFF", to_s1(R.latitude_offset).c_str(), "RPC");
  D.SetMetadataItem("LAT_SCALE", to_s1(R.latitude_scale).c_str(), "RPC");
  D.SetMetadataItem("LONG_OFF", to_s1(R.longitude_offset).c_str(), "RPC");
  D.SetMetadataItem("LONG_SCALE", to_s1(R.longitude_scale).c_str(), "RPC");
  D.SetMetadataItem("LINE_OFF", to_s1(R.line_offset).c_str(), "RPC");
  D.SetMetadataItem("LINE_SCALE", to_s1(R.line_scale).c_str(), "RPC");
  D.SetMetadataItem("SAMP_OFF", to_s1(R.sample_offset).c_str(), "RPC");
  D.SetMetadataItem("SAMP_SCALE", to_s1(R.sample_scale).c_str(), "RPC");
  std::string line_num = "";
  std::string line_den = "";
  std::string sample_num = "";
  std::string sample_den = "";
  for(int i = 0; i < 20; ++i) {
    line_num += to_s2(R.line_numerator[i]);
    line_den += to_s2(R.line_denominator[i]);
    sample_num += to_s2(R.sample_numerator[i]);
    sample_den += to_s2(R.sample_denominator[i]);
    if(i != 19) {
      line_num += " ";
      line_den += " ";
      sample_num += " ";
      sample_den += " ";
    }
  }
  D.SetMetadataItem("LINE_NUM_COEFF", line_num.c_str(), "RPC");
  D.SetMetadataItem("LINE_DEN_COEFF", line_den.c_str(), "RPC");
  D.SetMetadataItem("SAMP_NUM_COEFF", sample_num.c_str(), "RPC");
  D.SetMetadataItem("SAMP_DEN_COEFF", sample_den.c_str(), "RPC");

  // VICAR expects NITF corners when it finds an RPC. We estimiate this
  // by finding the corners at the height offset of the RPC.
  SimpleDem d(R.height_offset);
  boost::shared_ptr<GroundCoordinate> g1 =
    R.ground_coordinate(ImageCoordinate(-0.5, -0.5), d);
  boost::shared_ptr<GroundCoordinate> g2 =
    R.ground_coordinate(ImageCoordinate(-0.5, 
					    D.GetRasterXSize() - 0.5), d);
  boost::shared_ptr<GroundCoordinate> g3 =
    R.ground_coordinate(ImageCoordinate(D.GetRasterYSize() - 0.5, 
					D.GetRasterXSize() - 0.5), d);
  boost::shared_ptr<GroundCoordinate> g4 =
    R.ground_coordinate(ImageCoordinate(D.GetRasterYSize() - 0.5, 
					    -0.5), d);
  D.SetMetadataItem("NITF_CORNERLAT1", to_s2(g1->latitude()).c_str());
  D.SetMetadataItem("NITF_CORNERLON1", to_s2(g1->longitude()).c_str());
  D.SetMetadataItem("NITF_CORNERLAT2", to_s2(g2->latitude()).c_str());
  D.SetMetadataItem("NITF_CORNERLON2", to_s2(g2->longitude()).c_str());
  D.SetMetadataItem("NITF_CORNERLAT3", to_s2(g3->latitude()).c_str());
  D.SetMetadataItem("NITF_CORNERLON3", to_s2(g3->longitude()).c_str());
  D.SetMetadataItem("NITF_CORNERLAT4", to_s2(g4->latitude()).c_str());
  D.SetMetadataItem("NITF_CORNERLON4", to_s2(g4->longitude()).c_str());
}
