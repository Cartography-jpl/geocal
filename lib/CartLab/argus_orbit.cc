#include "argus_orbit.h"
#include "gdal_raster_image.h"
#include "gdal_raster_image.h"
#include "memory_raster_image.h"
#include "sub_raster_image.h"
#include "null_deleter.h"
#include "geocal_build_config.h"
#include <fstream>
#include <memory>
#include <sstream>
#include <vector>
#include <regex>
#include <boost/algorithm/string.hpp>
#include "string_to_number.h"
#include "geocal_serialize_support.h"
#ifdef HAVE_VICAR_RTL
#include "vicar_raster_image.h"
#endif

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void ArgusOrbitData::save(Archive& ar,
                          [[maybe_unused]] const unsigned int version) const
{
  ar& GEOCAL_BASE_OBJECT_NVP(AircraftOrbitData);
  // The name to write for this archive (ArchivePath::save_name).
  std::string file_name = file_name_.save_name();
  ar& GEOCAL_NVP_(camera_number) & GEOCAL_NVP(file_name);
}

template<class Archive>
void ArgusOrbitData::load(Archive& ar,
                          [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(AircraftOrbitData);
  std::string file_name;
  ar& GEOCAL_NVP_(camera_number) & GEOCAL_NVP(file_name);
  // Relative to the archive's directory (ArchivePath).
  file_name_ = ArchivePath(file_name);
}

template<class Archive>
void ArgusOrbit::save(Archive& ar,
                      [[maybe_unused]] const unsigned int version) const
{
  // The name to write for this archive (ArchivePath::save_name).
  std::string fname_save = fname.save_name();
  ar& GEOCAL_BASE_OBJECT_NVP(Orbit) & GEOCAL_NVP2("fname", fname_save);
}

template<class Archive>
void ArgusOrbit::load(Archive& ar, [[maybe_unused]] const unsigned int version)
{
  std::string fname_read;
  ar& GEOCAL_BASE_OBJECT_NVP(Orbit) & GEOCAL_NVP2("fname", fname_read);
  init(fname_read);
}

GEOCAL_SPLIT_IMPLEMENT(ArgusOrbit);
GEOCAL_SPLIT_IMPLEMENT(ArgusOrbitData);
#endif

//-----------------------------------------------------------------------
/// Add three color orthorectified image to an existing set of three
/// images. We currently don't try to do any feathering, instead we
/// simply add imagery if it is currently fill (value of 0), or crop
/// the data if it already has data.
//-----------------------------------------------------------------------

void ArgusOrbitData::add_ortho_to_image(const std::shared_ptr<RasterImage>& M1,
                                        const std::shared_ptr<RasterImage>& M2,
                                        const std::shared_ptr<RasterImage>& M3,
                                        const Camera& Cam, const Dem& D,
                                        int Border) const
{
  // The OrbitMapProjected here has been replace with
  // IgcMapProject. We could change this function to use this, but we
  // don't have any test data for this and don't use this function
  // anyways. For now, just throw an exception if this somehow gets
  // called.
  throw Exception("Not implemented");

  std::vector<std::shared_ptr<GroundCoordinate>> fp = footprint(Cam, D);
  SubRasterImage m1out(M1, fp, Border);
  SubRasterImage m2out(M2, fp, Border);
  SubRasterImage m3out(M3, fp, Border);
  std::vector<std::shared_ptr<RasterImage>> img =
      GdalRasterImage::read_all_bands(file_name_.resolved());
  std::shared_ptr<OrbitData> odp = const_pointer<OrbitData>(*this);
  std::shared_ptr<Camera> camp = const_pointer(Cam);
  std::shared_ptr<Dem> demp = const_pointer(D);
  // OrbitMapProjected m1(m1out.map_info(), odp, img[0], camp, demp);
  // OrbitMapProjected m2(m2out.map_info(), odp, img[1], camp, demp);
  // OrbitMapProjected m3(m3out.map_info(), odp, img[2], camp, demp);
  // copy_only_to_fill(m1, m1out);
  // copy_only_to_fill(m2, m2out);
  // copy_only_to_fill(m3, m3out);
}

//-----------------------------------------------------------------------
/// Save an three color orthorectified image to the given file. The
/// type should be "img", "tif", "tifjpeg" or "vicar" ("tif" uses LZW
/// lossless compression, "tifjpeg" uses jpeg lossy compression).
///
/// The MapInfo governs the map projection and pixel size used. We
/// however only write out the subset of MapInfo that is needed to
/// cover the footprint of this orthorectified image.
///
/// To speed up the processing, you can give a Grid_spacing > 1. We
/// calculate the position in the input image exactly at the
/// Grid_spacing locations, and do a bilinear interpolation in
/// between. If the Grid_spacing is 1, then no interpolation is done.
///
/// This is a somewhat specific function, but I had similar
/// functionality in Ruby code working with ARGUS data. Ruby is a nice
/// language, but just sucks at garbage collection. So we move this
/// functionality into this routine where we can control the lifetimes
/// of all of the data involved.
//-----------------------------------------------------------------------

void ArgusOrbitData::save_ortho(const MapInfo& Mi, const Camera& Cam,
                                const Dem& D,
                                [[maybe_unused]] const std::string& Fname,
                                [[maybe_unused]] const std::string& Type,
                                int Border,
                                [[maybe_unused]] int Grid_spacing) const
{
  // The OrbitMapProjected here has been replace with
  // IgcMapProject. We could change this function to use this, but we
  // don't have any test data for this and don't use this function
  // anyways. For now, just throw an exception if this somehow gets
  // called.
  throw Exception("Not implemented");

  MapInfo misub = Mi.cover(footprint(Cam, D), Border);
  std::vector<std::shared_ptr<RasterImage>> img =
      GdalRasterImage::read_all_bands(file_name_.resolved());
  std::shared_ptr<OrbitData> odp = const_pointer<OrbitData>(*this);
  std::shared_ptr<Camera> camp = const_pointer(Cam);
  std::shared_ptr<Dem> demp = const_pointer(D);
  // OrbitMapProjected m(misub, odp, img, camp, demp);
  // std::vector<std::shared_ptr<RasterImage> > mres;
  // mres.push_back(std::shared_ptr<RasterImage>(new
  //        MemoryRasterImage(misub)));
  // mres.push_back(std::shared_ptr<RasterImage>(new
  //        MemoryRasterImage(misub)));
  // mres.push_back(std::shared_ptr<RasterImage>(new
  //        MemoryRasterImage(misub)));
  // if(Grid_spacing == 1)
  //   m.write_multiple(mres);
  // else
  //   m.write_multiple(mres, Grid_spacing);
  // save_to_file(Fname, *mres[0], *mres[1], *mres[2], Type);
}

//-----------------------------------------------------------------------
/// Save file to given type.
//-----------------------------------------------------------------------

void ArgusOrbitData::save_to_file(const std::string& Fname,
                                  const RasterImage& m1, const RasterImage& m2,
                                  const RasterImage& m3,
                                  const std::string& Type)
{
  if(Type == "img") {
    GdalRasterImage::save_to_erdas(Fname, m1, m2, m3);
  } else if(Type == "tif") {
    // Compressed output seems to require that we generate a in memory
    // copy first. This lets GDAL write this out in the order it wants.
    GdalRasterImage::save(Fname, "GTiff", m1, m2, m3, GdalRasterImage::Byte,
                          "PHOTOMETRIC=RGB COMPRESS=LZW", true);
  } else if(Type == "tifjpeg") {
    // Compressed output seems to require that we generate a in memory
    // copy first. This lets GDAL write this out in the order it wants.
    GdalRasterImage::save(Fname, "GTiff", m1, m2, m3, GdalRasterImage::Byte,
                          "PHOTOMETRIC=RGB TILED=YES COMPRESS=JPEG", true);
  } else if(Type == "vicar") {
#ifdef HAVE_VICAR_RTL
    VicarRasterImage v1(Fname + "_r.img", m1.map_info());
    copy(m1, v1);
    VicarRasterImage v2(Fname + "_g.img", m1.map_info());
    copy(m2, v2);
    VicarRasterImage v3(Fname + "_b.img", m1.map_info());
    copy(m3, v3);
#else
    throw Exception(
        "Wasn't compiled with support for VICAR RTL. If you need thsi "
        "functionality, install the VICAR RTL and rebuild GeoCal");
#endif
  } else {
    throw Exception("Unrecognized type. Should be img, tif or vicar");
  }
}

//-----------------------------------------------------------------------
/// Access image for the given band. The band is 1 based, because that
/// is what Gdal uses.
//-----------------------------------------------------------------------

std::shared_ptr<GdalRasterImage> ArgusOrbitData::image(int band) const
{
  std::scoped_lock lock(gdal_data_mutex_);
  if(gdal_data_)
    return std::make_shared<GdalRasterImage>(gdal_data_, band);
  std::shared_ptr<GdalRasterImage> g =
      std::make_shared<GdalRasterImage>(file_name_.resolved(), band);
  gdal_data_ = g->gdal_data_base().data_set();
  return g;
}

//-----------------------------------------------------------------------
/// Print to stream.
//-----------------------------------------------------------------------

void ArgusOrbitData::print(std::ostream& Os) const
{
  Os << "ArgusOrbitData:\n"
     << "  Time:     " << time() << "\n"
     << "  File:     " << file_name() << "\n"
     << "  Camera:   " << camera_number() << "\n"
     << "  Position: " << position_geodetic() << "\n"
     << "  Roll:     " << roll() << " deg\n"
     << "  Pitch:    " << pitch() << " deg\n"
     << "  Heading:  " << heading() << " deg\n";
}

//-----------------------------------------------------------------------
/// Open the given file and use it to provide Orbit information. This
/// file should be a CSV file containing one record per line, with the
/// fields "File,Camera,Time,Lat,Lon,Alt,Roll,Pitch,Heading". The
/// first line is assumed to be a header, and is discarded. The second
/// line is the epoch that the times are measured relative to.
//-----------------------------------------------------------------------

ArgusOrbit::ArgusOrbit(const std::string& Fname)
{
  init(Fname);
}

void ArgusOrbit::init(const std::string& Fname)
{
  fname = ArchivePath(Fname, true);
  std::ifstream is(fname.resolved().c_str());
  if(!is) {
    Exception e;
    e << "Can't open file " << fname.description();
    throw e;
  }
  // Read line by line, so a last line without a newline is read and
  // an error names the file and the line (bug hunt finding 82: a
  // stream exception said only "basic_ios::clear: iostream error").
  std::string ln;
  int ln_n = 0;
  auto next_line = [&]() {
    while(std::getline(is, ln)) {
      ++ln_n;
      boost::algorithm::trim(ln);
      if(!ln.empty())
        return true;
    }
    if(is.bad()) {
      Exception e;
      e << "Error reading the ArgusOrbit file " << fname.description()
        << " after line number " << ln_n;
      throw e;
    }
    return false;
  };
  auto line_error = [&](const std::string& What) {
    Exception e;
    e << "Trouble reading the ArgusOrbit file " << fname.description()
      << " at line number " << ln_n << ", " << What;
    return e;
  };
  if(!next_line()) // Skip first line, which is a header
    throw line_error("the file is empty");
  if(!next_line())
    throw line_error("the epoch line is missing");
  Time epoch;
  {
    std::istringstream ins(ln);
    std::string d, t;
    ins >> d >> t;
    try {
      epoch = Time::parse_time(d + " " + t);
    } catch(const Exception& E) {
      throw line_error(std::string("trouble parsing the epoch: ") + E.what());
    }
  }
  std::array<double, 3> vel = {{0.0, 0.0, 0.0}};
  using time_data_map = std::multimap<Time, std::shared_ptr<ArgusOrbitData>>;

  /// Orbit data, indexed by the Time. This is a multimap because it
  /// is entirely possible to have multiple entries in the navigation
  /// file with the same time, e.g., two cameras collect data at the
  /// same time.
  time_data_map time_data;

  while(next_line()) {
    std::vector<std::string> ln_s;
    boost::algorithm::split(ln_s, ln, boost::algorithm::is_any_of(","));
    if(ln_s.size() != 9)
      throw line_error("expected 9 comma separated fields, found " +
                       std::to_string(ln_s.size()));
    for(std::string& f : ln_s)
      boost::algorithm::trim(f);
    std::string frame_fname = ln_s[0];
    // cam_index is a name line "CAM01"
    std::smatch m;
    if(!std::regex_match(ln_s[1], m, std::regex("\\D*(\\d+).*")))
      throw line_error("trouble parsing camera name");
    std::shared_ptr<ArgusOrbitData> od;
    try {
      int cam_index = string_to<int>(m[1].str());
      double toffset = string_to<double>(ln_s[2]);
      Geodetic pos(string_to<double>(ln_s[3]), string_to<double>(ln_s[4]),
                   string_to<double>(ln_s[5]));
      double roll = string_to<double>(ln_s[6]);
      double pitch = string_to<double>(ln_s[7]);
      double heading = string_to<double>(ln_s[8]);
      od = std::make_shared<ArgusOrbitData>(epoch + toffset, frame_fname,
                                            cam_index, pos, vel, roll, pitch,
                                            heading);
    } catch(const Exception& E) {
      throw line_error(E.what());
    }
    time_data.insert(std::make_pair(od->time(), od));
    orbit_data_map[od->time()] = od;
  }

  // Times that occur with row_time_tolerance seconds of each other
  // are considered to be in the same "row".
  int rown = -1;
  bool first = true;
  Time t;
  for(const time_data_map::value_type& vt : time_data) {
    if(first || (vt.first - t > row_time_tolerance)) {
      ++rown;
      t = vt.first;
      first = false;
    }
    // Insert the ArgusOrbitData at the entry rown, camera number. If
    // there was already an entry for this row and camera, we print a
    // warning message and keep the second one, as the message says and
    // as the orbit does (orbit_data_map keeps the last record of a
    // time; time_data has records of the same time in the file's
    // order). Bug hunt finding 180: row_data kept the first.
    auto key = std::make_pair(rown, vt.second->camera_number());
    auto [it, inserted] = row_data.insert(std::make_pair(key, vt.second));
    if(!inserted) {
      std::cerr << "Warning: While reading the ArgusOrbit file "
                << fname.description() << "\n "
                << "We found two records for camera number "
                << vt.second->camera_number()
                << " that are near the time offset "
                << vt.second->time() - epoch << "\n"
                << "Occurred at the image file " << vt.second->file_name()
                << ". Using the second file, and throwing away the first\n";
      it->second = vt.second;
    }
  }
  number_row_ = rown + 1;
  initialize();
}

//-----------------------------------------------------------------------
/// Print to stream.
//-----------------------------------------------------------------------

void ArgusOrbit::print(std::ostream& Os) const
{
  Os << "ArgusOrbit:\n"
     << "  File:       " << fname.written() << "\n"
     << "  Number row: " << number_row() << "\n";
}

//-----------------------------------------------------------------------
/// This finds the first row with orbit and image data for the given
/// camera. We then read the metadata from the image do determine the
/// reported focal length. If we don't have any orbit or image data
/// for the camera, we return -1.
//-----------------------------------------------------------------------

double ArgusOrbit::focal_length(int camera_num) const
{
  for(int i = 0; i < number_row(); ++i)
    if(nav(i, camera_num).get() && !nav(i, camera_num)->file_name().empty())
      return nav(i, camera_num)->image()->metadata<double>("EXIF_FocalLength");
  return -1;
}

//-----------------------------------------------------------------------
/// Return the ArgusOrbitData for the given row and camera, or if we
/// don't have any data there return a null pointer.
//-----------------------------------------------------------------------

std::shared_ptr<ArgusOrbitData> ArgusOrbit::nav(int row, int camera_num) const
{
  row_map::const_iterator i = row_data.find(std::make_pair(row, camera_num));
  if(i == row_data.end())
    return std::shared_ptr<ArgusOrbitData>();
  return i->second;
}

//-----------------------------------------------------------------------
/// Generate a mosaic that fits the given MapInfo, sampling each of
/// the orbit data.
/// We save this to the given file, with the given Type.
//-----------------------------------------------------------------------

void ArgusOrbitData::mosaic(
    const std::vector<std::shared_ptr<ArgusOrbitData>>& Od,
    const std::vector<std::shared_ptr<Camera>>& Cam, const Dem& D,
    const MapInfo& Mi, const std::string& Fname, const std::string& Type,
    int Border)
{
  std::shared_ptr<MemoryRasterImage> m1 =
      std::make_shared<MemoryRasterImage>(Mi);
  std::shared_ptr<MemoryRasterImage> m2 =
      std::make_shared<MemoryRasterImage>(Mi);
  std::shared_ptr<MemoryRasterImage> m3 =
      std::make_shared<MemoryRasterImage>(Mi);
  std::fill(m1->data().data(), m1->data().data() + m1->data().numElements(), 0);
  std::fill(m2->data().data(), m2->data().data() + m2->data().numElements(), 0);
  std::fill(m3->data().data(), m3->data().data() + m3->data().numElements(), 0);
  for(const std::shared_ptr<ArgusOrbitData>& odv : Od) {
    std::cerr << "  Processing " << odv->file_name() << "\n";
    try {
      odv->add_ortho_to_image(
          m1, m2, m3, *Cam[static_cast<std::size_t>(odv->camera_number() - 1)],
          D, Border);
    } catch(const NoCoverage& E) {
      std::cerr << "  Skipping file, it has no coverage with MapInfo\n";
    }
  }
  save_to_file(Fname, *m1, *m2, *m3, Type);
}
