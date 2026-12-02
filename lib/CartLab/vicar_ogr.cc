#include "vicar_ogr.h"
#include <mutex>
#include "raster_multifile.h"
#include <format>
#include "string_to_number.h"
#include "gdal_raster_image.h"
#include "geocal_temp_file.h"
#include "geotiff_file.h"
#include <boost/utility.hpp>
#include <cstdio>

using namespace GeoCal;

namespace {
//-----------------------------------------------------------------------
/// Held by every VicarOgr conversion: they go through GDAL with
/// temporary GeoTIFF files, and (for VicarFile) the VICAR RTL, so one
/// runs at a time, across all the VicarOgr objects (vogr and vlogr).
/// The conversions are made when a file is opened or its map changes,
/// so this costs nothing measurable.
//-----------------------------------------------------------------------

std::mutex& conversion_mutex()
{
  static std::mutex m;
  return m;
}

//-----------------------------------------------------------------------
/// The N numbers of a VICAR GEOTIFF tag label ("(1, 2, 3)"). A label
/// with fewer numbers raises, naming the tag and the file (P16 S33: it
/// raised std::out_of_range from substr, naming neither).
//-----------------------------------------------------------------------

blitz::Array<double, 1> parse_tag_values(std::string Vs, int N,
                                         const std::string& Tag,
                                         const std::string& Fname)
{
  for(char& c : Vs)
    if(c == '(' || c == ')' || c == ',')
      c = ' ';
  blitz::Array<double, 1> v(N);
  size_t iend = 0;
  for(int i = 0; i < N; ++i) {
    size_t istart =
        (iend == std::string::npos ? iend : Vs.find_first_not_of(' ', iend));
    if(istart == std::string::npos) {
      Exception e;
      e << "VICAR label GEOTIFF " << Tag << " of file " << Fname << " has " << i
        << " values, " << N << " are needed";
      throw e;
    }
    iend = Vs.find_first_of(' ', istart);
    v(i) = parse_double(Vs.substr(istart, iend - istart).c_str());
  }
  return v;
}
} // namespace

//-----------------------------------------------------------------------
/// Constructor. Normally we only have one of these objects around,
/// although nothing is hurt if you create multiple copies.
//-----------------------------------------------------------------------

VicarOgr::VicarOgr()
  : tag_to_vicar_name([] {
      std::map<int, std::string> res;
      for(const auto* tags : {&GeotiffFile::geotiff_tag_ascii(),
                              &GeotiffFile::geotiff_tag_double(),
                              &GeotiffFile::geotiff_tag_short()})
        for(GeotiffFile::geokey_t t : *tags)
          res[static_cast<int>(t)] = GeotiffFile::key_name_uppercase(t);
      return res;
    }())
{
  // Make sure we have registered all the drivers, including geotiff.
  GdalRegister::gdal_register();
}

//-----------------------------------------------------------------------
/// We can use the same code to create a gtiff file with the same
/// labels as either a VicarFile or a VicarLiteFile. We use a template
/// so we don't need to replace the code.
//-----------------------------------------------------------------------

template<class T>
void VicarOgr::vicar_to_gtiff_template(const T& F, const char* Fname)
{
  // Write out all of the keys we find in the VICAR file into the
  // temporary file.
  GeotiffFile g(Fname, "w");
  for(GeotiffFile::geokey_t t : GeotiffFile::geotiff_tag_short()) {
    if(F.has_label("GEOTIFF " + tag_to_vicar_name.at(t))) {
      std::string tv = F.label_string(tag_to_vicar_name.at(t), "GEOTIFF");
      GeotiffFile::geocode_t v =
          static_cast<GeotiffFile::geocode_t>(parse_int(tv.c_str()));
      // Special handling to override GTRASTERTYPEGEOKEY and force
      // pixel is area. This is a workaround for an error in SRTM
      // data, see VicarFile force_area_pixel description for details.
      if(F.force_area_pixel() &&
         tag_to_vicar_name.at(t) == "GTRASTERTYPEGEOKEY")
        v = 1; // Force RasterPixelIsArea, which is
               // code 1.
      g.set_key(t, v);
    }
  }
  for(GeotiffFile::geokey_t t : GeotiffFile::geotiff_tag_double()) {
    if(F.has_label("GEOTIFF " + tag_to_vicar_name.at(t))) {
      std::string tv = F.label_string(tag_to_vicar_name.at(t), "GEOTIFF");
      double v = parse_double(tv.c_str());
      g.set_key(t, v);
    }
  }
  for(GeotiffFile::geokey_t t : GeotiffFile::geotiff_tag_ascii()) {
    if(F.has_label("GEOTIFF " + tag_to_vicar_name.at(t))) {
      std::string v = F.label_string(tag_to_vicar_name.at(t), "GEOTIFF");
      g.set_key(t, v);
    }
  }
  if(F.has_label("GEOTIFF MODELPIXELSCALETAG")) {
    blitz::Array<double, 1> v =
        parse_tag_values(F.label_string("MODELPIXELSCALETAG", "GEOTIFF"), 3,
                         "MODELPIXELSCALETAG", F.file_name());
    g.set_tiftag(GeotiffFile::TIFFTAG_GEOPIXELSCALE, v);
  }
  if(F.has_label("GEOTIFF MODELTIEPOINTTAG")) {
    blitz::Array<double, 1> v =
        parse_tag_values(F.label_string("MODELTIEPOINTTAG", "GEOTIFF"), 6,
                         "MODELTIEPOINTTAG", F.file_name());
    g.set_tiftag(GeotiffFile::TIFFTAG_GEOTIEPOINTS, v);
  }
  if(F.has_label("GEOTIFF MODELTRANSFORMATIONTAG")) {
    blitz::Array<double, 1> v =
        parse_tag_values(F.label_string("MODELTRANSFORMATIONTAG", "GEOTIFF"),
                         16, "MODELTRANSFORMATIONTAG", F.file_name());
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
     parse_int(F.label_string("GTMODELTYPEGEOKEY", "GEOTIFF").c_str()) == 2)
    g.set_key(GeotiffFile::GeographicTypeGeoKey,
              static_cast<GeotiffFile::geocode_t>(4326));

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
  const MapInfo& m = gd.map_info();

  //----------------------------------------------------------------
  // The MapInfo returned by gd is correct except that the size is
  // wrong, since we shrunk the data down to 1x1. Create the full size
  // MapInfo and return it.
  //
  // The full size map is built with the MapInfo constructor, not
  // returned from subset: the constructor applies our longitude
  // convention (latitude_range_correct), so a geodetic map that
  // crosses 180 becomes a Geodetic360 map, as GDAL and VicarLiteFile
  // give (bug hunt finding 130). The 1x1 map read from the temporary
  // file never crosses it.
  //----------------------------------------------------------------

  MapInfo full = m.subset(0, 0, F.number_sample(), F.number_line());
  return MapInfo(full.coordinate_converter_ptr(), full.transform(),
                 full.number_x_pixel(), full.number_y_pixel(), full.is_point());
}

//-----------------------------------------------------------------------
/// Create a 1 pixel geotiff file that contains all the geotiff labels
/// from the Vicar file.
//-----------------------------------------------------------------------

void VicarOgr::vicar_to_gtiff(const VicarFile& F, const std::string& Fname)
{
  // The VicarFile calls take serial_io_mutex() (the RTL): take it first
  // here too, so the two locks are always taken in the same order.
  const std::scoped_lock lk(serial_io_mutex(), conversion_mutex());
  vicar_to_gtiff_template(F, Fname.c_str());
}

//-----------------------------------------------------------------------
/// Create a 1 pixel geotiff file that contains all the geotiff labels
/// from the Vicar file.
//-----------------------------------------------------------------------

void VicarOgr::vicar_to_gtiff(const VicarLiteFile& F, const std::string& Fname)
{
  const std::scoped_lock lk(conversion_mutex());
  vicar_to_gtiff_template(F, Fname.c_str());
}

//-----------------------------------------------------------------------
/// Read the metadata from a Vicar File, and use to create a MapInfo
/// based on GDAL.
//-----------------------------------------------------------------------

MapInfo VicarOgr::from_vicar(const VicarFile& F)
{
  // The VicarFile calls take serial_io_mutex() (the RTL): take it first
  // here too, so the two locks are always taken in the same order.
  const std::scoped_lock lk(serial_io_mutex(), conversion_mutex());
  return from_vicar_template(F);
}

//-----------------------------------------------------------------------
/// Read the metadata from a VicarLiteFile, and use to create a MapInfo
/// based on GDAL.
//-----------------------------------------------------------------------

MapInfo VicarOgr::from_vicar(const VicarLiteFile& F)
{
  const std::scoped_lock lk(conversion_mutex());
  return from_vicar_template(F);
}

//-----------------------------------------------------------------------
/// Use a MapInfo to write the GeoTIFF metadata for a Vicar File.
//-----------------------------------------------------------------------

void VicarOgr::to_vicar(const MapInfo& Mi, VicarFile& F)
{
  // The VicarFile calls take serial_io_mutex() (the RTL): take it first
  // here too, so the two locks are always taken in the same order.
  const std::scoped_lock lk(serial_io_mutex(), conversion_mutex());
  GeoCalTempFile ft;

  //----------------------------------------------------------------
  // Shrink MapInfo down to 1 pixel, since we don't need to create a
  // full size GeoTIFF file
  //----------------------------------------------------------------

  MapInfo mi2 = Mi.subset(0, 0, 1, 1);
  {
    GdalRasterImage g(ft.temp_fname(), "gtiff", mi2, 1, GdalRasterImage::Byte);
  } // Destructor called, which flushes data to disk.

  // Now open the file back as a GeoTIFF file and copy keys we find to
  // VICAR.

  GeotiffFile g(ft.temp_fname(), "r");

  //----------------------------------------------------------------
  // Delete the map labels already in the file, so none of an old
  // map is left: a north up map is written as MODELTIEPOINTTAG and
  // MODELPIXELSCALETAG, a rotated one as MODELTRANSFORMATIONTAG, and
  // a projection has its own geokeys (bug hunt finding 130: the old
  // ones were kept, and the readers took the old map). The other
  // labels of the GEOTIFF property (the RPC, NAIF_CODE, the RSM file)
  // are kept.
  //----------------------------------------------------------------

  for(const auto& [t, name] : tag_to_vicar_name)
    if(F.has_label("GEOTIFF " + name))
      F.label_delete(name, "GEOTIFF");
  for(const char* name :
      {"MODELPIXELSCALETAG", "MODELTIEPOINTTAG", "MODELTRANSFORMATIONTAG"})
    if(F.has_label(std::string("GEOTIFF ") + name))
      F.label_delete(name, "GEOTIFF");

  // The numbers are written with std::format rather than snprintf,
  // which follows the process's locale (a decimal comma).
  for(GeotiffFile::geokey_t t : GeotiffFile::geotiff_tag_short()) {
    if(g.has_key(t)) {
      GeotiffFile::geocode_t v = g.get_key<GeotiffFile::geocode_t>(t);
      std::string s = std::to_string(v);
      s.append("(").append(GeotiffFile::value_name(t, v)).append(")");
      F.label_set(tag_to_vicar_name.at(t), s, "GEOTIFF");
    }
  }
  for(GeotiffFile::geokey_t t : GeotiffFile::geotiff_tag_double()) {
    if(g.has_key(t)) {
      double v = g.get_key<double>(t);
      std::string s = std::format("{:.12g}", v);
      F.label_set(tag_to_vicar_name.at(t), s, "GEOTIFF");
    }
  }
  for(GeotiffFile::geokey_t t : GeotiffFile::geotiff_tag_ascii()) {
    if(g.has_key(t)) {
      std::string v = g.get_key<std::string>(t);
      F.label_set(tag_to_vicar_name.at(t), v, "GEOTIFF");
    }
  }

  if(g.has_tiftag(GeotiffFile::TIFFTAG_GEOPIXELSCALE)) {
    blitz::Array<double, 1> scale = g.get_tiftag<blitz::Array<double, 1>>(
        GeotiffFile::TIFFTAG_GEOPIXELSCALE);
    std::string s;
    if(scale.rows() == 2) // Fill in 0.0 for third entry if
                          // missing
      s = std::format("({:.12g},{:.12g},0.0)", scale(0), scale(1));
    else if(scale.rows() == 3)
      s = std::format("({:.12g},{:.12g},{:.12g})", scale(0), scale(1),
                      scale(2));
    else
      throw Exception("Not sure how to interpret TIFFTAG_GEOPIXELSCALE");
    F.label_set("MODELPIXELSCALETAG", s, "GEOTIFF");
  }
  if(g.has_tiftag(GeotiffFile::TIFFTAG_GEOTIEPOINTS)) {
    blitz::Array<double, 1> tiepoint = g.get_tiftag<blitz::Array<double, 1>>(
        GeotiffFile::TIFFTAG_GEOTIEPOINTS);
    if(tiepoint.rows() != 6)
      throw Exception("Not sure how to interpret TIFFTAG_GEOTIEPOINTS");
    std::string s = std::format(
        "({:.12g},{:.12g},{:.12g},{:.12g},{:.12g},{:.12g})", tiepoint(0),
        tiepoint(1), tiepoint(2), tiepoint(3), tiepoint(4), tiepoint(5));
    F.label_set("MODELTIEPOINTTAG", s, "GEOTIFF");
  }
  if(g.has_tiftag(GeotiffFile::TIFFTAG_GEOTRANSMATRIX)) {
    blitz::Array<double, 1> transform = g.get_tiftag<blitz::Array<double, 1>>(
        GeotiffFile::TIFFTAG_GEOTRANSMATRIX);
    if(transform.rows() != 16)
      throw Exception("Not sure how to interpret TIFFTAG_GEOTRANSMATRIX");
    // Every element with 12 significant digits. (Elements 6, 7, 14
    // and 15 used to be written with "%12g", a width of 12 rather than
    // a precision, so with 6 digits and padded with spaces.)
    std::string s = "(";
    for(int i = 0; i < 16; ++i)
      s += std::format("{}{:.12g}", (i == 0 ? "" : ","), transform(i));
    s += ")";
    F.label_set("MODELTRANSFORMATIONTAG", s, "GEOTIFF");
  }
}
