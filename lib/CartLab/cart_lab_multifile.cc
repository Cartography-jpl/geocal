#include "cart_lab_multifile.h"
#include <array>
#include "gdal_raster_image.h"
#include "constant_raster_image.h"
#include "geocal_serialize_support.h"
#include "geocal_temp_file.h"
#include <algorithm>
#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <filesystem>
#include <memory>
#include <regex>
#include "string_to_number.h"
#include <memory>
#include <format>
#include <gdal_utils.h>
#include <cpl_string.h>
#include <cpl_conv.h>
#include "vicar_raster_image.h"
#include <utility>

using namespace GeoCal;

namespace {
//-----------------------------------------------------------------------
/// GDAL's gdalbuildvrt as a library call: write the VRT file Dest for
/// the files Src, with the gdalbuildvrt arguments Arg.
//-----------------------------------------------------------------------

void gdal_build_vrt(const std::string& Dest,
                    const std::vector<std::string>& Src,
                    const std::vector<std::string>& Arg)
{
  GdalRegister::gdal_register();
  CPLStringList arg, src;
  for(const std::string& a : Arg)
    arg.AddString(a.c_str());
  for(const std::string& f : Src)
    src.AddString(f.c_str());
  std::unique_ptr<GDALBuildVRTOptions, decltype(&GDALBuildVRTOptionsFree)> opt(
      GDALBuildVRTOptionsNew(arg.List(), nullptr), &GDALBuildVRTOptionsFree);
  if(!opt)
    throw Exception("Bad arguments to gdalbuildvrt: " +
                    std::string(CPLGetLastErrorMsg()));
  int err = 0;
  GDALDatasetUniquePtr d(GDALDataset::FromHandle(GDALBuildVRT(
      Dest.c_str(), src.Count(), nullptr, src.List(), opt.get(), &err)));
  if(!d || err)
    throw Exception("CartLabMultifile::create_subset_file: building the VRT "
                    "file " +
                    Dest + " failed: " + std::string(CPLGetLastErrorMsg()));
}

//-----------------------------------------------------------------------
/// GDAL's gdal_translate as a library call. Arg is the argument string
/// as you would give it to the program (quotes group words).
//-----------------------------------------------------------------------

void gdal_translate(const std::string& Dest, const std::string& Src,
                    const std::string& Arg)
{
  GdalRegister::gdal_register();
  CPLStringList arg(CSLTokenizeString(Arg.c_str()));
  std::unique_ptr<GDALTranslateOptions, decltype(&GDALTranslateOptionsFree)>
      opt(GDALTranslateOptionsNew(arg.List(), nullptr),
          &GDALTranslateOptionsFree);
  if(!opt)
    throw Exception("Bad arguments to gdal_translate (\"" + Arg +
                    "\"): " + std::string(CPLGetLastErrorMsg()));
  GDALDatasetUniquePtr in(
      GDALDataset::FromHandle(GDALOpen(Src.c_str(), GA_ReadOnly)));
  int err = 0;
  GDALDatasetUniquePtr d;
  if(in)
    d.reset(GDALDataset::FromHandle(GDALTranslate(
        Dest.c_str(), GDALDataset::ToHandle(in.get()), opt.get(), &err)));
  if(!d || err)
    throw Exception("CartLabMultifile::create_subset_file: gdal_translate " +
                    Arg + " failed: " + std::string(CPLGetLastErrorMsg()));
}
} // namespace
#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION

template<class Archive>
void CartLabMultifile::save(Archive& ar,
                            [[maybe_unused]] const unsigned int version) const
{
  GEOCAL_GENERIC_BASE(RasterImage);
  GEOCAL_BASE(RasterImageVariable, RasterImage)
  GEOCAL_BASE(RasterMultifile, RasterImageVariable)
  GEOCAL_BASE(CartLabMultifile, RasterMultifile);
  int number_file = number_tile();
  // The name to write for this archive (ArchivePath::save_name).
  std::string dirbase_save = dirbase.save_name();
  ar& GEOCAL_NVP2("dirbase", dirbase_save) & GEOCAL_NVP(number_line_per_tile) &
      GEOCAL_NVP(number_sample_per_tile) & GEOCAL_NVP(number_tile_each_file) &
      GEOCAL_NVP(file_name_end) & GEOCAL_NVP(lat_ref) & GEOCAL_NVP(lon_ref) &
      GEOCAL_NVP(mi_ref) & GEOCAL_NVP_(no_coverage_is_error) &
      GEOCAL_NVP_(no_coverage_fill_value) & GEOCAL_NVP(number_file);
}

template<class Archive>
void CartLabMultifile::load(Archive& ar,
                            [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(RasterImage);
  GEOCAL_BASE(RasterImageVariable, RasterImage)
  GEOCAL_BASE(RasterMultifile, RasterImageVariable)
  GEOCAL_BASE(CartLabMultifile, RasterMultifile);
  int number_file;
  std::string dirbase_read;
  ar& GEOCAL_NVP2("dirbase", dirbase_read) & GEOCAL_NVP(number_line_per_tile) &
      GEOCAL_NVP(number_sample_per_tile) & GEOCAL_NVP(number_tile_each_file) &
      GEOCAL_NVP(file_name_end) & GEOCAL_NVP(lat_ref) & GEOCAL_NVP(lon_ref) &
      GEOCAL_NVP(mi_ref) & GEOCAL_NVP_(no_coverage_is_error) &
      GEOCAL_NVP_(no_coverage_fill_value) & GEOCAL_NVP(number_file);
  // Relative to the archive's directory (ArchivePath).
  dirbase = ArchivePath(dirbase_read, true);
  RasterMultifile::init(number_file, no_coverage_is_error_,
                        no_coverage_fill_value_);
  init_loc_to_file();
}

template<class Archive>
void GdalCartLabMultifile::serialize(Archive& ar, const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(CartLabMultifile);
  if(version > 1)
    ar& GEOCAL_NVP(file_spacing_number_line) &
        GEOCAL_NVP(file_spacing_number_sample);
  GEOCAL_SPLIT_SAVE_LOAD(ar, version);
}

template<class Archive>
void GdalCartLabMultifile::save(
    [[maybe_unused]] Archive& Ar,
    [[maybe_unused]] const unsigned int version) const
{
  // Nothing more to do
}

template<class Archive>
void GdalCartLabMultifile::load([[maybe_unused]] Archive& Ar,
                                const unsigned int version)
{
  // Default value, which is what we have most of the time, is 1 pixel
  // overlap.  Fall back to this if we are using an older version
  // without these values saved.
  if(version < 1) {
    file_spacing_number_line = mi_ref.number_y_pixel() - 1;
    file_spacing_number_sample = mi_ref.number_x_pixel() - 1;
  }
}

template<class Archive>
void VicarCartLabMultifile::serialize(Archive& ar, const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(CartLabMultifile) &
      GEOCAL_NVP(favor_memory_mapped) & GEOCAL_NVP(force_area_pixel);
  if(version > 1)
    ar& GEOCAL_NVP(file_spacing_number_line) &
        GEOCAL_NVP(file_spacing_number_sample);
  GEOCAL_SPLIT_SAVE_LOAD(ar, version);
}

template<class Archive>
void VicarCartLabMultifile::save(
    [[maybe_unused]] Archive& Ar,
    [[maybe_unused]] const unsigned int version) const
{
  // Nothing more to do
}

template<class Archive>
void VicarCartLabMultifile::load([[maybe_unused]] Archive& Ar,
                                 const unsigned int version)
{
  // Default value, which is what we have most of the time, is 1 pixel
  // overlap.  Fall back to this if we are using an older version
  // without these values saved.
  if(version < 1) {
    file_spacing_number_line = mi_ref.number_y_pixel() - 1;
    file_spacing_number_sample = mi_ref.number_x_pixel() - 1;
  }
}

template<class Archive>
void VicarCartLabMultifileSetup::serialize(
    Archive& ar, [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(VicarCartLabMultifile);
}

GEOCAL_SPLIT_IMPLEMENT(CartLabMultifile);
GEOCAL_IMPLEMENT(GdalCartLabMultifile);
GEOCAL_IMPLEMENT(VicarCartLabMultifile);
GEOCAL_IMPLEMENT(VicarCartLabMultifileSetup);
#endif

CartLabMultifile::CartLabMultifile(const std::string& Dir,
                                   const std::string& Dir_env_variable,
                                   int Number_line_per_tile,
                                   int Number_sample_per_tile,
                                   int Number_tile_each_file, int Number_tile,
                                   bool No_coverage_is_error,
                                   int No_coverage_fill_value)
  : RasterMultifile(Number_tile, No_coverage_is_error, No_coverage_fill_value),
    dirbase(Dir, true), number_line_per_tile(Number_line_per_tile),
    number_sample_per_tile(Number_sample_per_tile),
    number_tile_each_file(Number_tile_each_file)
{
  if(dirbase.empty() && !Dir_env_variable.empty()) {
    char* t = getenv(Dir_env_variable.c_str());
    if(!t)
      throw Exception("Need to either pass in the directory of the cart lab "
                      "database, or set the environment variable " +
                      Dir_env_variable);
    dirbase = ArchivePath(t, true);
  }
}

//-----------------------------------------------------------------------
/// Change to longitude 0 to 360 (for working near the date line). The
/// files are placed again, so the old lookup and the open files are
/// dropped (finding 128: they were kept, so a pixel read the file of
/// its old place).
//-----------------------------------------------------------------------

void CartLabMultifile::change_to_geodetic360()
{
  mi_ref.change_to_geodetic360();
  loc_to_file = LocationToFile();
  reset_file_cache();
  init_loc_to_file_360();
}

//-----------------------------------------------------------------------
/// Change back to longitude -180 to 180.
//-----------------------------------------------------------------------

void CartLabMultifile::change_to_geodetic()
{
  mi_ref.change_to_geodetic();
  loc_to_file = LocationToFile();
  reset_file_cache();
  init_loc_to_file();
}

//-----------------------------------------------------------------------
/// Derived classes should call init_loc_to_file() in their
/// constructor, after filling in information listed below.
/// Note that RasterMultifile also has a init function which may need
/// to be called.
///
/// We look at mi_ref to determine if we are using Geodetic or Geodetic360
//-----------------------------------------------------------------------

void CartLabMultifile::init_loc_to_file()
{
  // We find the files by listing the directory, so it needs to exist
  // (also when reading a serialized object).
  if(!std::filesystem::is_directory(dirbase.resolved())) {
    Exception e;
    e << "The CartLabMultifile directory '" << dirbase.description()
      << "' doesn't exist";
    throw e;
  }
  if(mi_ref.is_geodetic_360()) {
    init_loc_to_file_360();
    return;
  }
  // If we flipped to and from 360, lon_ref might be > 180. handle
  // that
  if(lon_ref >= 180)
    lon_ref -= 360;
  std::regex fname_regex("([ns])(\\d+)([ew])(\\d+)" + file_name_end);
  std::smatch m;
  std::vector<std::string> flist;
  std::vector<int> loffset;
  std::vector<int> soffset;
  int lmin = 0, lmax = 0, smin = 0, smax = 0;
  for(const std::filesystem::directory_entry& d :
      std::filesystem::directory_iterator(dirbase.resolved())) {
    std::string fname = d.path().filename().string();
    // Ignore files that have names we don't recognize (e.g., a README
    // file or something like that with the data files). This also
    // breaks the files we do recognize into the pieces we need to
    // determine the upper left corner

    double x0, y0, x1, y1;
    mi_ref.coordinate(Geodetic(lat_ref, lon_ref), x0, y0);
    mi_ref.coordinate(Geodetic(lat_ref + 1, lon_ref + 1), x1, y1);
    int num_per_deg_lat = static_cast<int>(round(y1 - y0));
    int num_per_deg_lon = static_cast<int>(round(x1 - x0));
    if(std::regex_match(fname, m, fname_regex)) {
      flist.push_back(d.path().string());
      // Note that this is *not* the ULC of the file. There is a
      // border around the file (of 6 pixels). However this border is
      // the same for all the files, so we can determine the relative
      // position of the files by comparing the lat/lon between files.
      int lat = string_to<int>(m[2].str()) * (m[1] == "n" ? 1 : -1);
      int lon = string_to<int>(m[4].str()) * (m[3] == "e" ? 1 : -1);
      // Calculate the line/sample relative to our initial mapinfo.
      int loff = (lat - lat_ref) * num_per_deg_lat;
      int soff = (lon - lon_ref) * num_per_deg_lon;
      loffset.push_back(loff);
      soffset.push_back(soff);
      lmin = std::min(loff, lmin);
      smin = std::min(soff, smin);
      lmax = std::max(loff, lmax);
      smax = std::max(soff, smax);
    }
  }
  if(flist.empty()) {
    Exception e;
    e << "No data files found at " << dirbase.description();
    throw e;
  }
  first_file = flist[0];
  // Calculate the map_info that fill cover all the data.
  map_info_ = std::make_shared<MapInfo>(
      mi_ref.subset(smin, lmin, smax - smin + mi_ref.number_x_pixel(),
                    lmax - lmin + mi_ref.number_y_pixel()));
  number_line_ = map_info().number_y_pixel();
  number_sample_ = map_info().number_x_pixel();
  number_tile_line_ = number_line_;
  number_tile_sample_ = number_sample_;

  // Now go back through and populate loc_to_file.
  for(std::vector<std::string>::size_type i = 0; i < flist.size(); ++i)
    loc_to_file.add(loffset[i] - lmin, soffset[i] - smin,
                    loffset[i] - lmin + mi_ref.number_y_pixel(),
                    soffset[i] - smin + mi_ref.number_x_pixel(), flist[i]);
}

//-----------------------------------------------------------------------
/// Variation of init_loc_to_file that has longitude going from 0 to
/// 360, useful for working near the dateline.
//-----------------------------------------------------------------------

void CartLabMultifile::init_loc_to_file_360()
{
  if(lon_ref < 0)
    lon_ref += 360;
  std::regex fname_regex("([ns])(\\d+)([ew])(\\d+)" + file_name_end);
  std::smatch m;
  std::vector<std::string> flist;
  std::vector<int> loffset;
  std::vector<int> soffset;
  int lmin = 0, lmax = 0, smin = 0, smax = 0;
  for(const std::filesystem::directory_entry& d :
      std::filesystem::directory_iterator(dirbase.resolved())) {
    std::string fname = d.path().filename().string();
    // Ignore files that have names we don't recognize (e.g., a README
    // file or something like that with the data files). This also
    // breaks the files we do recognize into the pieces we need to
    // determine the upper left corner

    double x0, y0, x1, y1;
    mi_ref.coordinate(Geodetic360(lat_ref, lon_ref), x0, y0);
    mi_ref.coordinate(Geodetic360(lat_ref + 1, lon_ref + 1), x1, y1);
    int num_per_deg_lat = static_cast<int>(round(y1 - y0));
    int num_per_deg_lon = static_cast<int>(round(x1 - x0));
    if(std::regex_match(fname, m, fname_regex)) {
      flist.push_back(d.path().string());
      // Note that this is *not* the ULC of the file. There is a
      // border around the file (of 6 pixels). However this border is
      // the same for all the files, so we can determine the relative
      // position of the files by comparing the lat/lon between files.
      int lat = string_to<int>(m[2].str()) * (m[1] == "n" ? 1 : -1);
      int lon = string_to<int>(m[4].str()) * (m[3] == "e" ? 1 : -1);
      if(lon < 0)
        lon += 360;
      // Calculate the line/sample relative to our initial mapinfo.
      int loff = (lat - lat_ref) * num_per_deg_lat;
      int soff = (lon - lon_ref) * num_per_deg_lon;
      loffset.push_back(loff);
      soffset.push_back(soff);
      lmin = std::min(loff, lmin);
      smin = std::min(soff, smin);
      lmax = std::max(loff, lmax);
      smax = std::max(soff, smax);
    }
  }
  if(flist.empty()) {
    Exception e;
    e << "No data files found at " << dirbase.description();
    throw e;
  }
  first_file = flist[0];
  // Calculate the map_info that fill cover all the data.
  map_info_ = std::make_shared<MapInfo>(
      mi_ref.subset(smin, lmin, smax - smin + mi_ref.number_x_pixel(),
                    lmax - lmin + mi_ref.number_y_pixel()));
  number_line_ = map_info().number_y_pixel();
  number_sample_ = map_info().number_x_pixel();
  number_tile_line_ = number_line_;
  number_tile_sample_ = number_sample_;

  // Now go back through and populate loc_to_file.
  for(std::vector<std::string>::size_type i = 0; i < flist.size(); ++i)
    loc_to_file.add(loffset[i] - lmin, soffset[i] - smin,
                    loffset[i] - lmin + mi_ref.number_y_pixel(),
                    soffset[i] - smin + mi_ref.number_x_pixel(), flist[i]);
}

//-----------------------------------------------------------------------
/// The file loc_to_file has for the pixel (the first added that covers
/// it, which get_file opens), without opening it. Where there is no
/// file, a cell of the file grid (mi_ref's size) if no file overlaps
/// it, else just this pixel.
//-----------------------------------------------------------------------

bool CartLabMultifile::file_cell(int Line, int Sample,
                                 RasterMultifileCell& C) const
{
  std::size_t index;
  int x1, y1, x2, y2;
  if(loc_to_file.find_index(Line, Sample, index, x1, y1, x2, y2)) {
    C = RasterMultifileCell{.key = static_cast<long>(index),
                            .line_offset = x1,
                            .sample_offset = y1,
                            .number_line = x2 - x1,
                            .number_sample = y2 - y1,
                            .has_file = true};
    return true;
  }
  // No file: the largest rectangle we can cheaply find around the pixel
  // that no file overlaps. Start from the cell of the file grid
  // (mi_ref's size), or the whole image without one, and cut it back
  // around the files (clip_no_file). Files often overlap their
  // neighbours by a pixel, so a cell next to a file loses an edge strip
  // rather than becoming one pixel.
  int l0 = 0, s0 = 0, l1 = number_line(), s1 = number_sample();
  const int nl = mi_ref.number_y_pixel();
  const int ns = mi_ref.number_x_pixel();
  if(nl > 0 && ns > 0) {
    l0 = (Line / nl) * nl;
    s0 = (Sample / ns) * ns;
    l1 = std::min(l0 + nl, number_line());
    s1 = std::min(s0 + ns, number_sample());
  }
  clip_no_file(Line, Sample, l0, s0, l1, s1);
  C = RasterMultifileCell{.key = -1,
                          .line_offset = l0,
                          .sample_offset = s0,
                          .number_line = l1 - l0,
                          .number_sample = s1 - s0,
                          .has_file = false};
  return true;
}

//-----------------------------------------------------------------------
/// The next file loc_to_file has for the pixel after file After_key.
//-----------------------------------------------------------------------

bool CartLabMultifile::other_file_cell(int Line, int Sample, long After_key,
                                       RasterMultifileCell& C) const
{
  std::size_t index;
  int x1, y1, x2, y2;
  if(!loc_to_file.find_index(Line, Sample, index, x1, y1, x2, y2,
                             static_cast<std::size_t>(After_key) + 1))
    return false;
  C = RasterMultifileCell{.key = static_cast<long>(index),
                          .line_offset = x1,
                          .sample_offset = y1,
                          .number_line = x2 - x1,
                          .number_sample = y2 - y1,
                          .has_file = true};
  return true;
}

//-----------------------------------------------------------------------
/// The file of cell Key (a loc_to_file index), opened whatever the
/// pixel.
//-----------------------------------------------------------------------

RasterMultifileTile CartLabMultifile::get_cell_file(long Key, int UNUSED(Line),
                                                    int UNUSED(Sample)) const
{
  return open_one(loc_to_file.file_name(static_cast<std::size_t>(Key)));
}

//-----------------------------------------------------------------------
/// Cut the rectangle around the pixel back so no file range overlaps
/// it, other than ranges containing the pixel (each cut is on a side
/// where the pixel is outside the range, keeping the most area).
//-----------------------------------------------------------------------

void CartLabMultifile::clip_no_file(int Line, int Sample, int& L0, int& S0,
                                    int& L1, int& S1) const
{
  for(const auto& r : loc_to_file.ranges_in_region(L0, S0, L1 - L0, S1 - S0))
    cut_around(Line, Sample, L0, S0, L1, S1, r[0], r[1], r[2], r[3]);
}

RasterMultifileTile GdalCartLabMultifile::get_file(int Line, int Sample) const
{
  auto fname_list = loc_to_file.find_region(Line, Sample, 1, 1);
  for(auto& fname : fname_list) {
    RasterMultifileTile res = open_one(fname);
    if(res.in_tile(Line, Sample))
      return res;
  }
  if(!no_coverage_is_error_) {
    // Note that this ConstantRasterImage *doesn't* have the 1 pixel overlap we often
    // have with multifile. We don't know that the edge of the next tile doesn't
    // have data.
    std::shared_ptr<RasterImage> cf(new ConstantRasterImage(
        file_spacing_number_line, file_spacing_number_sample,
        no_coverage_fill_value_));
    int ln = (Line / cf->number_line()) * cf->number_line();
    int smp = (Sample / cf->number_sample()) * cf->number_sample();
    return RasterMultifileTile(cf, ln, smp);
  } else {
    return RasterMultifileTile();
  }
}

//-----------------------------------------------------------------------
/// Open one file through GDAL, with its offsets in this image.
//-----------------------------------------------------------------------

RasterMultifileTile
GdalCartLabMultifile::open_one(const std::string& Fname) const
{
  std::shared_ptr<GdalRasterImage> f = std::make_shared<GdalRasterImage>(
      Fname, 1, number_tile_each_file, false, number_line_per_tile,
      number_sample_per_tile);
  ImageCoordinate ic =
      coordinate(*(f->ground_coordinate(ImageCoordinate(0, 0))));
  return RasterMultifileTile(f, static_cast<int>(round(ic.line)),
                             static_cast<int>(round(ic.sample)));
}

//-----------------------------------------------------------------------
/// Open one VICAR file, with its offsets in this image. If we are using
/// memory mapped io by preference, try that first. We allow this to
/// fail, the file might be too large to do memory mapped io (particular
/// on the mac, which is limited to 2G).
//-----------------------------------------------------------------------

RasterMultifileTile
VicarCartLabMultifile::open_one(const std::string& Fname) const
{
  std::shared_ptr<RasterImage> f =
      vicar_open(Fname, 1, VicarFile::READ, favor_memory_mapped,
                 number_line_per_tile, number_tile_each_file, force_area_pixel);
  ImageCoordinate ic =
      coordinate(*(f->ground_coordinate(ImageCoordinate(0, 0))));
  return RasterMultifileTile(f, static_cast<int>(round(ic.line)),
                             static_cast<int>(round(ic.sample)));
}

RasterMultifileTile VicarCartLabMultifile::get_file(int Line, int Sample) const
{
  auto fname_list = loc_to_file.find_region(Line, Sample, 1, 1);
  for(auto& fname : fname_list) {
    RasterMultifileTile res = open_one(fname);
    if(res.in_tile(Line, Sample))
      return res;
  }
  if(!no_coverage_is_error_) {
    // Note that this ConstantRasterImage *doesn't* have the 1 pixel overlap we often
    // have with multifile. We don't know that the edge of the next tile doesn't
    // have data.
    std::shared_ptr<RasterImage> cf(new ConstantRasterImage(
        file_spacing_number_line, file_spacing_number_sample,
        no_coverage_fill_value_));
    int ln = (Line / cf->number_line()) * cf->number_line();
    int smp = (Sample / cf->number_sample()) * cf->number_sample();
    return RasterMultifileTile(cf, ln, smp);
  } else {
    return RasterMultifileTile();
  }
}

//-----------------------------------------------------------------------
/// Create a stand alone file that contains a subset of the full file.
/// This handles whatever mosaicing/subsetting is needed for the
/// underlying tile files. We use GDAL to generate this, so you pass
/// in the driver to use like you do with a GdalRasterImage (e.g.,
/// "gtiff") and whatever options (e.g.,
/// "TILED=YES BLOCKXSIZE=16 BLOCKYSIZE=32 COMPRESS=JPEG
/// JPEG_QUALITY=90").
/// We cover the given set of points, along with whatever boundary you
/// request (just like MapInfo cover function).
///
/// Note that datasets often have holes in them (e.g., no data over
/// the ocean). These get filled in as zero. It is perfectly possible
/// (and not an error) for there to be *no* data over the desired
/// subset. In that case, we create a file with all zeros.
///
/// This executes the command shell gdalbuildvrt, which must be in the
/// path. Right now with GDAL the same functionality can't be done
/// through C++, but there is talk of making VRTBuilder found in
/// gdalbuildvrt available. For now though, we just use a system call.
///
/// You can either supply a set of points to cover (which will use the
/// native map_info() for this object), or you can supply an explicit
/// Desired_map_info (e.g., you are matching an existing file in
/// extent and resolution).
///
/// You can optionally supply an argument string to use with
/// gdal_translate on the gdalbuildvrt file before writing to the
/// output. This can be useful to do things like change the output
/// type or scale the data. See gdal_translate documentation for what
/// these options should be (e.g., "-ot Int16 -outsize 50% 50% -r
/// average" to convert to Int16 and 2x2 pixel averaging to make a
/// coarser image).
//-----------------------------------------------------------------------

void CartLabMultifile::create_subset_file(
    const std::string& Oname, const std::string& Driver,
    const std::vector<std::shared_ptr<GroundCoordinate>>& Pt,
    const std::shared_ptr<MapInfo>& Desired_map_info,
    const std::string& Translate_arg, const std::string& Options, int Boundary,
    bool Verbose) const
{
  std::shared_ptr<MapInfo> msub;
  if(Desired_map_info)
    msub = Desired_map_info;
  else
    msub = std::make_shared<MapInfo>(map_info().cover(Pt, Boundary));
  // Check that map projection uses the same coordinates, we don't
  // handle with this function doing something like converting to UTM.
  if(!map_info().coordinate_converter().is_same(msub->coordinate_converter()))
    throw Exception("Desired_map_info needs to be in the same coordinate "
                    "system as CartLabMultifile.");
  ImageCoordinate ic = coordinate(*msub->ground_coordinate(0, 0));
  ImageCoordinate icend = coordinate(
      *msub->ground_coordinate(msub->number_x_pixel(), msub->number_y_pixel()));
  int lstart = static_cast<int>(floor(ic.line));
  int sstart = static_cast<int>(floor(ic.sample));
  int numl = (static_cast<int>(ceil(icend.line))) - lstart;
  int nums = (static_cast<int>(ceil(icend.sample))) - sstart;
  if(Verbose)
    std::cout << "Looking for region (" << lstart << ", " << sstart
              << ") size (" << numl << ", " << nums << ")\n";
  std::vector<std::string> flist =
      loc_to_file.find_region(lstart, sstart, numl, nums);
  if(flist.empty()) {
    if(Verbose)
      std::cout << "No files cover that area, creating a file of all zeros\n";
  }
  std::vector<double> lat, lon;
  Geodetic g1 = Geodetic(*msub->ground_coordinate(-0.5, -0.5));
  Geodetic g2 =
      Geodetic(*msub->ground_coordinate(-0.5, msub->number_y_pixel() - 0.5));
  Geodetic g3 = Geodetic(*msub->ground_coordinate(
      msub->number_x_pixel() - 0.5, msub->number_y_pixel() - 0.5));
  Geodetic g4 =
      Geodetic(*msub->ground_coordinate(msub->number_x_pixel() - 0.5, -0.5));
  double lat_min =
      std::min({g1.latitude(), g2.latitude(), g3.latitude(), g4.latitude()});
  double lat_max =
      std::max({g1.latitude(), g2.latitude(), g3.latitude(), g4.latitude()});
  double lon1 = g1.longitude();
  double lon2 = g2.longitude();
  double lon3 = g3.longitude();
  double lon4 = g4.longitude();
  if(is_geodetic_360()) {
    if(lon1 < 0)
      lon1 += 360;
    if(lon2 < 0)
      lon2 += 360;
    if(lon3 < 0)
      lon3 += 360;
    if(lon4 < 0)
      lon4 += 360;
  }
  double lon_min = std::min({lon1, lon2, lon3, lon4});
  double lon_max = std::max({lon1, lon2, lon3, lon4});
  double tres_lon =
      fabs((msub->ulc_x() - msub->lrc_x()) / msub->number_x_pixel());
  double tres_lat =
      fabs((msub->ulc_y() - msub->lrc_y()) / msub->number_y_pixel());
  // We ran into a case where gdalbuildvrt created a vrt file with one
  // of the files having a zero size (it was once that just touched
  // the edge of the desired map info). To work around this, do the
  // vrt in two steps - one just joins the files together and the
  // other subsets it.
  //
  // These are GDAL's gdalbuildvrt and gdal_translate, called as
  // library functions with the arguments the programs take. (We used
  // to run the programs through the shell, which needed them on the
  // PATH and broke on a file name with a space.)

  std::vector<std::string> src = flist;
  // Make sure we have at least one file in the list, even if this
  // doesn't actually cover the area at all. This will force
  // gdalbuildvrt to make an empty file
  if(src.empty())
    src.push_back(first_file);
  std::vector<std::string> subset_arg = {"-te",
                                         std::format("{:.12g}", lon_min),
                                         std::format("{:.12g}", lat_min),
                                         std::format("{:.12g}", lon_max),
                                         std::format("{:.12g}", lat_max),
                                         "-tr",
                                         std::format("{:.12g}", tres_lon),
                                         std::format("{:.12g}", tres_lat),
                                         "-r",
                                         "average"};
  GeoCalTempFile f;
  GeoCalTempFile f2;
  if(Verbose) {
    std::cout << "GDAL build vrt: " << f.temp_fname();
    for(const std::string& fl : src)
      std::cout << " " << fl;
    std::cout << "\nGDAL build vrt:";
    for(const std::string& a : subset_arg)
      std::cout << " " << a;
    std::cout << " " << f2.temp_fname() << " " << f.temp_fname() << "\n";
  }
  gdal_build_vrt(f.temp_fname(), src, {});
  gdal_build_vrt(f2.temp_fname(), {f.temp_fname()}, subset_arg);
  // GDAL 3.10 and later reads the sources of a VRT in parallel threads
  // by default (VRT_NUM_THREADS=ALL_CPUS). The tiles are often VICAR
  // files, and the VICAR GDAL plugin (on the VICAR RTL) isn't thread
  // safe: a subset spanning two tiles failed at random ("not recognized
  // as being in a supported file format", or a segmentation fault), and
  // could give wrong pixels. So read the VRT in this thread only. The
  // option is set for this thread, and restored when we return. (Found
  // in EMIT with GDAL 3.13; building the VRTs reads only metadata.)
  CPLConfigOptionSetter vrt_one_thread("VRT_NUM_THREADS", "1", false);
  if(!Translate_arg.empty()) {
    std::string t2 = std::string(f2.temp_fname()) + "_2";
    if(Verbose)
      std::cout << "GDAL translate: " << Translate_arg << " " << f2.temp_fname()
                << " " << t2 << "\n";
    gdal_translate(t2, f2.temp_fname(), Translate_arg);
    GdalRasterImage d(t2);
    gdal_create_copy(Oname, Driver, *d.data_set(), Options);
    unlink(t2.c_str());
  } else {
    GdalRasterImage d(f2.temp_fname());
    gdal_create_copy(Oname, Driver, *d.data_set(), Options);
  }
}
