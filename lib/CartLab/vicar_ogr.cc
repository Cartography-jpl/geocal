#include "vicar_ogr.h"
#include "locale_number.h"
#include "gdal_raster_image.h"
#include "geocal_temp_file.h"
#include "geotiff_file.h"
#include <boost/utility.hpp>
#include <stdio.h>

using namespace GeoCal;

//-----------------------------------------------------------------------
// The N numbers of a VICAR GEOTIFF tag label ("(1, 2, 3)"). A label
// with fewer numbers raises, naming the tag and the file (geocal 2.0
// P16 S33: it raised std::out_of_range from substr, naming neither).
//-----------------------------------------------------------------------

static blitz::Array<double, 1> vicar_ogr_tag_values(std::string Vs, int N,
						    const std::string& Tag,
						    const std::string& Fname)
{
  BOOST_FOREACH(char& c, Vs)
    if(c == '(' || c == ')' || c == ',')
      c = ' ';
  blitz::Array<double, 1> v(N);
  size_t iend = 0;
  for(int i = 0; i < N; ++i) {
    size_t istart = (iend == std::string::npos ? iend :
		     Vs.find_first_not_of(" ", iend));
    if(istart == std::string::npos) {
      Exception e;
      e << "VICAR label GEOTIFF " << Tag << " of file " << Fname << " has "
	<< i << " values, " << N << " are needed";
      throw e;
    }
    iend = Vs.find_first_of(" ", istart);
    v(i) = c_atof(Vs.substr(istart, iend - istart).c_str());
  }
  return v;
}

//-----------------------------------------------------------------------
/// Constructor. Normally we only have one of these objects around,
/// although nothing is hurt if you create multiple copies.
//-----------------------------------------------------------------------

VicarOgr::VicarOgr()
{
  BOOST_FOREACH(GeotiffFile::geokey_t t, GeotiffFile::geotiff_tag_ascii())
    tag_to_vicar_name[(int) t] = GeotiffFile::key_name_uppercase(t);
  BOOST_FOREACH(GeotiffFile::geokey_t t, GeotiffFile::geotiff_tag_double())
    tag_to_vicar_name[(int) t] = GeotiffFile::key_name_uppercase(t);
  BOOST_FOREACH(GeotiffFile::geokey_t t, GeotiffFile::geotiff_tag_short())
    tag_to_vicar_name[(int) t] = GeotiffFile::key_name_uppercase(t);
  // Make sure we have registered all the drivers, including geotiff.
  GdalRegister::gdal_register();
}

//-----------------------------------------------------------------------
/// We can use the same code to create a gtiff file with the same
/// labels as either a VicarFile or a VicarLiteFile. We use a template
/// so we don't need to replace the code.
//-----------------------------------------------------------------------

template<class T> void VicarOgr::vicar_to_gtiff_template(const T& F, const char*Fname) 
{
  // Write out all of the keys we find in the VICAR file into the
  // temporary file.
  GeotiffFile g(Fname, "w");
  BOOST_FOREACH(GeotiffFile::geokey_t t, GeotiffFile::geotiff_tag_short()) {
    if(F.has_label("GEOTIFF " + tag_to_vicar_name[t])) {
      std::string tv = F.label_string(tag_to_vicar_name[t],
				      "GEOTIFF");
      GeotiffFile::geocode_t v = (GeotiffFile::geocode_t) atoi(tv.c_str());
      // Special handling to override GTRASTERTYPEGEOKEY and force
      // pixel is area. This is a workaround for an error in SRTM
      // data, see VicarFile force_area_pixel description for details.
      if(F.force_area_pixel() &&
	 tag_to_vicar_name[t] == "GTRASTERTYPEGEOKEY")
	v = 1;		// Force RasterPixelIsArea, which is
                        // code 1.
      g.set_key(t, v);
    }
  }
  BOOST_FOREACH(GeotiffFile::geokey_t t, GeotiffFile::geotiff_tag_double()) {
    if(F.has_label("GEOTIFF " + tag_to_vicar_name[t])) {
      std::string tv = F.label_string(tag_to_vicar_name[t],
				      "GEOTIFF");
      double v = c_atof(tv.c_str());
      g.set_key(t, v);
    }
  }
  BOOST_FOREACH(GeotiffFile::geokey_t t, GeotiffFile::geotiff_tag_ascii()) {
    if(F.has_label("GEOTIFF " + tag_to_vicar_name[t])) {
      std::string v = F.label_string(tag_to_vicar_name[t], "GEOTIFF");
      g.set_key(t, v);
    }
  }
  if(F.has_label("GEOTIFF MODELPIXELSCALETAG")) {
    blitz::Array<double, 1> v =
      vicar_ogr_tag_values(F.label_string("MODELPIXELSCALETAG", "GEOTIFF"), 3,
			   "MODELPIXELSCALETAG", F.file_name());
    g.set_tiftag(GeotiffFile::TIFFTAG_GEOPIXELSCALE, v);
  }
  if(F.has_label("GEOTIFF MODELTIEPOINTTAG")) {
    blitz::Array<double, 1> v =
      vicar_ogr_tag_values(F.label_string("MODELTIEPOINTTAG", "GEOTIFF"), 6,
			   "MODELTIEPOINTTAG", F.file_name());
    g.set_tiftag(GeotiffFile::TIFFTAG_GEOTIEPOINTS, v);
  }
  if(F.has_label("GEOTIFF MODELTRANSFORMATIONTAG")) {
    blitz::Array<double, 1> v =
      vicar_ogr_tag_values(F.label_string("MODELTRANSFORMATIONTAG", "GEOTIFF"), 16,
			   "MODELTRANSFORMATIONTAG", F.file_name());
    g.set_tiftag(GeotiffFile::TIFFTAG_GEOTRANSMATRIX, v);
  }

  //----------------------------------------------------------------
  // Special handling for the Geographic case. VICAR files sometimes
  // leave off the GeographicTypeGeoKey in the Geographic case. This 
  // is required by GDAL to know what to do with the file. So check
  // if we have a geographic model w/o the GeographicTypeGeoKey
  // specified, and if so add a WGS84 key. The Key is "4326", and
  // this corresponds to "GCS_WGS_84".
  //----------------------------------------------------------------

  if(!F.has_label("GEOTIFF GEOGRAPHICTYPEGEOKEY") &&
     F.has_label("GEOTIFF GTMODELTYPEGEOKEY") &&
     atoi(F.label_string("GTMODELTYPEGEOKEY", "GEOTIFF").c_str()) 
     == 2)
    g.set_key(GeotiffFile::GeographicTypeGeoKey, (GeotiffFile::geocode_t) 4326);
  
  //----------------------------------------------------------------
  // Set other tags needed to make a valid file, and write data.
  // This is just a 1x1 file.
  //----------------------------------------------------------------

  g.write_1x1_file();
  g.write_key();
}

//-----------------------------------------------------------------------
/// We can use the same code to get MapInfo for either a VicarFile or
/// a VicarLiteFile. We use a template here so we don't need to repeat
/// our code
//-----------------------------------------------------------------------

template<class T> MapInfo VicarOgr::from_vicar_template(const T& F) 
{
  GeoCalTempFile f;
  vicar_to_gtiff_template(F, f.temp_fname().c_str());

  GdalRasterImage gd(f.temp_fname());
  MapInfo m = gd.map_info();

//----------------------------------------------------------------
// The MapInfo returned by gd is correct except that the size is
// wrong, since we shrunk the data down to 1x1. Create the full size
// MapInfo and return it.  
//----------------------------------------------------------------

  return m.subset(0, 0, F.number_sample(), F.number_line());
}


//-----------------------------------------------------------------------
/// Create a 1 pixel geotiff file that contains all the geotiff labels
/// from the Vicar file.
//-----------------------------------------------------------------------

void VicarOgr::vicar_to_gtiff(const VicarFile& F, const std::string& Fname)
{
  vicar_to_gtiff_template(F, Fname.c_str());
}

//-----------------------------------------------------------------------
/// Create a 1 pixel geotiff file that contains all the geotiff labels
/// from the Vicar file.
//-----------------------------------------------------------------------

void VicarOgr::vicar_to_gtiff(const VicarLiteFile& F, const std::string& Fname)
{
  vicar_to_gtiff_template(F, Fname.c_str());
}

//-----------------------------------------------------------------------
/// Read the metadata from a Vicar File, and use to create a MapInfo
/// based on GDAL.
//-----------------------------------------------------------------------

MapInfo VicarOgr::from_vicar(const VicarFile& F)
{
  return from_vicar_template(F);
}

//-----------------------------------------------------------------------
/// Read the metadata from a VicarLiteFile, and use to create a MapInfo
/// based on GDAL.
//-----------------------------------------------------------------------

MapInfo VicarOgr::from_vicar(const VicarLiteFile& F)
{
  return from_vicar_template(F);
}

//-----------------------------------------------------------------------
/// Use a MapInfo to write the GeoTIFF metadata for a Vicar File.
//-----------------------------------------------------------------------

void VicarOgr::to_vicar(const MapInfo& Mi, VicarFile& F)
{
  GeoCalTempFile ft;

//----------------------------------------------------------------
// Shrink MapInfo down to 1 pixel, since we don't need to create a
// full size GeoTIFF file
//----------------------------------------------------------------

  MapInfo mi2 = Mi.subset(0,0,1,1);
  {
    GdalRasterImage g(ft.temp_fname(), "gtiff", mi2, 1,
			    GdalRasterImage::Byte);
  } // Destructor called, which flushes data to disk.

  // Now open the file back as a GeoTIFF file and copy keys we find to
  // VICAR.

  GeotiffFile g(ft.temp_fname(), "r");
  // The numbers are written with c_format rather than snprintf, which
  // follows the process's locale (a decimal comma).
  BOOST_FOREACH(GeotiffFile::geokey_t t, GeotiffFile::geotiff_tag_short()) {
    if(g.has_key(t)) {
      GeotiffFile::geocode_t v = g.get_key<GeotiffFile::geocode_t>(t);
      std::string s = std::to_string(v);
      s = s + "(" + GeotiffFile::value_name(t, v) + ")";
      F.label_set(tag_to_vicar_name[t], s, "GEOTIFF");
    }
  }
  BOOST_FOREACH(GeotiffFile::geokey_t t, GeotiffFile::geotiff_tag_double()) {
    if(g.has_key(t)) {
      double v = g.get_key<double>(t);
      std::string s = c_format(v, 'g', 12);
      F.label_set(tag_to_vicar_name[t], s, "GEOTIFF");
    }
  }
  BOOST_FOREACH(GeotiffFile::geokey_t t, GeotiffFile::geotiff_tag_ascii()) {
    if(g.has_key(t)) {
      std::string v = g.get_key<std::string>(t);
      F.label_set(tag_to_vicar_name[t], v, "GEOTIFF");
    }
  }
  
  if(g.has_tiftag(GeotiffFile::TIFFTAG_GEOPIXELSCALE)) {
    blitz::Array<double,1> scale =
      g.get_tiftag<blitz::Array<double,1> >(GeotiffFile::TIFFTAG_GEOPIXELSCALE);
    std::string s;
    if(scale.rows() == 2)	// Fill in 0.0 for third entry if
				// missing
      s = "(" + c_format(scale(0), 'g', 12) + "," +
	c_format(scale(1), 'g', 12) + ",0.0)";
    else if(scale.rows() == 3)
      s = "(" + c_format(scale(0), 'g', 12) + "," +
	c_format(scale(1), 'g', 12) + "," + c_format(scale(2), 'g', 12) + ")";
    else
      throw Exception("Not sure how to interpret TIFFTAG_GEOPIXELSCALE");
    F.label_set("MODELPIXELSCALETAG", s, "GEOTIFF");
  }
  if(g.has_tiftag(GeotiffFile::TIFFTAG_GEOTIEPOINTS)) {
    blitz::Array<double,1> tiepoint =
      g.get_tiftag<blitz::Array<double,1> >(GeotiffFile::TIFFTAG_GEOTIEPOINTS);
    if(tiepoint.rows() != 6)
      throw Exception("Not sure how to interpret TIFFTAG_GEOTIEPOINTS");
    std::string s = "(";
    for(int i = 0; i < 6; ++i)
      s += (i == 0 ? "" : ",") + c_format(tiepoint(i), 'g', 12);
    s += ")";
    F.label_set("MODELTIEPOINTTAG", s, "GEOTIFF");
  }
  if(g.has_tiftag(GeotiffFile::TIFFTAG_GEOTRANSMATRIX)) {
    blitz::Array<double,1> transform =
     g.get_tiftag<blitz::Array<double,1> >(GeotiffFile::TIFFTAG_GEOTRANSMATRIX);
    if(transform.rows() != 16)
      throw Exception("Not sure how to interpret TIFFTAG_GEOTRANSMATRIX");
    // Every element with 12 significant digits. (Elements 6, 7, 14
    // and 15 used to be written with "%12g", a width of 12 rather than
    // a precision, so with 6 digits and padded with spaces.)
    std::string s = "(";
    for(int i = 0; i < 16; ++i)
      s += (i == 0 ? "" : ",") + c_format(transform(i), 'g', 12);
    s += ")";
    F.label_set("MODELTRANSFORMATIONTAG", s, "GEOTIFF");
  }
}
