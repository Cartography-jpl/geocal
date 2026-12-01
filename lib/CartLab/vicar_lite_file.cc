#include "geocal_build_config.h"
#include "string_to_number.h"
#include "vicar_lite_file.h"
#include <boost/tokenizer.hpp>
#include "geocal_serialize_support.h"
#include "serialize_function.h"
#include "rsm_nitf.h"
#include <filesystem>
#include <memory>
#ifdef HAVE_VICAR_RTL
#ifdef HAVE_GDAL
#define USE_VICAR_OGR /**/
#endif
#include "vicar_ogr.h"
#include <utility>
#include <array>
#include <cerrno>
#include <cstring>
#include <cstdint>
#include <iomanip>
#include <string_view>
#include <vector>
#endif
using namespace GeoCal;

#ifdef USE_VICAR_OGR
namespace {
VicarOgr vlogr;
} // namespace
#endif

namespace {
//-----------------------------------------------------------------------
// The GEOTIFF labels are parsed as VicarFile and vicar_ogr.cc do, with
// parse_int and parse_double, which refuse a value that isn't a number.
// They were read with >> and the stream never looked at: a value that
// wasn't a number was 0 and the ones after it memory never set (finding
// 77).
//-----------------------------------------------------------------------

// The code at the start of a GeoKey label, e.g. 2 in
// "2(ModelTypeGeographic)".
int geokey_code(const std::string& V, const std::string& Key,
                const std::string& Fname)
{
  try {
    return parse_int(V.c_str());
  } catch(const Exception&) {
    throw Exception("VICAR file {} has GEOTIFF label {} '{}', which doesn't "
                    "start with a number",
                    Fname, Key, V);
  }
}

// The first N numbers of a GeoTIFF tag label, e.g. "(0.5,0.25,0)". Values
// after the first N (a second tie point, say) aren't read, as before.
std::vector<double> tag_values(const std::string& V, std::size_t N,
                               const std::string& Tag, const std::string& Fname)
{
  std::string t = V;
  for(char& c : t)
    if(c == '(' || c == ')' || c == ',')
      c = ' ';
  std::vector<double> res;
  const char* p = t.c_str();
  while(res.size() < N) {
    while(*p == ' ')
      ++p;
    if(*p == '\0')
      throw Exception("VICAR file {} has GEOTIFF label {} '{}' with {} "
                      "values, {} are needed",
                      Fname, Tag, V, res.size(), N);
    const char* end = p;
    double v;
    try {
      v = parse_double(p, &end);
    } catch(const Exception&) {
      v = 0;
      end = p;
    }
    if(end == p || (*end != ' ' && *end != '\0'))
      throw Exception("VICAR file {} has GEOTIFF label {} '{}': value {} "
                      "isn't a number",
                      Fname, Tag, V, res.size() + 1);
    res.push_back(v);
    p = end;
  }
  return res;
}
} // namespace

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void VicarLiteFile::save(Archive& ar, const unsigned int UNUSED(version)) const
{
  GEOCAL_GENERIC_BASE(VicarLiteFile);
  // The name to write for this archive (ArchivePath::save_name).
  std::string fname = fname_.save_name();
  ar& GEOCAL_NVP2("fname", fname) & GEOCAL_NVP_(access) &
      GEOCAL_NVP_(force_area_pixel);
}

template<class Archive>
void VicarLiteFile::load(Archive& ar, const unsigned int UNUSED(version))
{
  GEOCAL_GENERIC_BASE(VicarLiteFile);
  std::string fname;
  ar& GEOCAL_NVP2("fname", fname) & GEOCAL_NVP_(access) &
      GEOCAL_NVP_(force_area_pixel);
  // Relative to the archive's directory, not the current one.
  initialize(ArchivePath(fname, true), access_, force_area_pixel_);
}

template<class Archive>
void VicarLiteRasterImage::save(Archive& ar,
                                const unsigned int UNUSED(version)) const
{
  GEOCAL_BASE(VicarLiteRasterImage, RasterImage);
  GEOCAL_GENERIC_BASE(RasterImage);
  ar& GEOCAL_NVP_(band) & GEOCAL_NVP_(f) & GEOCAL_NVP_(force_map_info) &
      GEOCAL_NVP_(number_tile_line) & GEOCAL_NVP_(number_tile_sample);
}

template<class Archive>
void VicarLiteRasterImage::load(Archive& ar, const unsigned int UNUSED(version))
{
  GEOCAL_BASE(VicarLiteRasterImage, RasterImage);
  GEOCAL_GENERIC_BASE(RasterImage);
  ar& GEOCAL_NVP_(band) & GEOCAL_NVP_(f) & GEOCAL_NVP_(force_map_info) &
      GEOCAL_NVP_(number_tile_line) & GEOCAL_NVP_(number_tile_sample);
  initialize();
}

template<class Archive>
void VicarLiteDem::serialize(Archive& ar, const unsigned int UNUSED(version))
{
  ar& GEOCAL_BASE_OBJECT_NVP(DemMapInfo) & GEOCAL_NVP_(band) & GEOCAL_NVP_(f);
}

GEOCAL_SPLIT_IMPLEMENT(VicarLiteFile);
GEOCAL_SPLIT_IMPLEMENT(VicarLiteRasterImage);
GEOCAL_IMPLEMENT(VicarLiteDem);
#endif

//-----------------------------------------------------------------------
/// Determine if a given file is a VICAR file or not.
///
/// This looks for the first few characters of the file being "LBLSIZE="
//-----------------------------------------------------------------------

bool VicarLiteFile::is_vicar_file(const std::string& Fname)
{
  std::ifstream in(Fname.c_str());
  std::array<char, 8> buf{}; // 8 is length of "LBLSIZE="
  in.read(buf.data(), buf.size());
  return std::string_view(buf.data(), buf.size()) == "LBLSIZE=";
}

//-----------------------------------------------------------------------
/// Open an existing VICAR file for reading or update.
///
/// The Force_area_pixel forces the file to be treated as
/// "pixel as area" rather than "pixel as point". This is really just
/// meant as a work around for the SRTM data, which incorrectly labels
/// the data as "point" rather than "area". Since this is a 15 meter
/// difference, it matters for many applications. Most users should
/// just ignore this value.
//-----------------------------------------------------------------------

void VicarLiteFile::initialize(const ArchivePath& Fname, access_type Access,
                               bool Force_area_pixel)
{
  access_ = Access;
  fname_ = Fname;
  force_area_pixel_ = Force_area_pixel;
  // A directory opens, then fails at the first read with a stream error
  std::error_code ec;
  if(std::filesystem::is_directory(fname_.resolved(), ec))
    throw Exception("Trouble opening file " + fname_.description() +
                    ": it is a directory");
  f_ = std::make_shared<std::fstream>(
      fname_.resolved().c_str(),
      (Access == READ ? std::ios_base::in
                      : std::ios_base::in | std::ios_base::out));
  // Checked before exceptions() is set, which throws at once for a stream
  // that failed to open ("basic_ios::clear: iostream error", no file name).
  if(!f_->is_open()) {
    const int err = errno;
    throw Exception("Trouble opening file " + fname_.description() +
                    (Access == READ ? " for reading: " : " for update: ") +
                    std::strerror(err));
  }
  f_->exceptions(std::ios_base::badbit | std::ios_base::failbit);

  //-----------------------------------------------------------------------
  // Read in labels and process them.
  //-----------------------------------------------------------------------

  std::string label_data = read_label(data_offset_);
  process_label(label_data);
  int byte_per_pixel;
  if(label<std::string>("FORMAT") == "BYTE") {
    byte_per_pixel = 1;
    type_ = VICAR_BYTE;
  } else if(label<std::string>("FORMAT") == "HALF") {
    byte_per_pixel = 2;
    type_ = VICAR_HALF;
  } else if(label<std::string>("FORMAT") == "FULL") {
    byte_per_pixel = 4;
    type_ = VICAR_FULL;
  } else if(label<std::string>("FORMAT") == "REAL") {
    byte_per_pixel = 4;
    type_ = VICAR_FLOAT;
  } else if(label<std::string>("FORMAT") == "DOUB") {
    byte_per_pixel = 8;
    type_ = VICAR_DOUBLE;
  } else {
    throw Exception("Unrecognized type");
  }
  number_line_ = label<int>("NL");
  number_sample_ = label<int>("NS");
  number_band_ = label<int>("NB");
  number_line_binary_ = label<int>("NLB");
  {
    // 64 bit, then checked: the int product could overflow
    const int recsize = label<int>("RECSIZE");
    const std::int64_t off =
        data_offset_ + static_cast<std::int64_t>(number_line_binary_) * recsize;
    if(recsize < 0 || number_line_binary_ < 0 || !std::in_range<int>(off)) {
      Exception e;
      e << "Trouble reading the VICAR label of file " << fname_.description()
        << ": bad NLB=" << number_line_binary_ << " or RECSIZE=" << recsize;
      throw e;
    }
    data_offset_ = static_cast<int>(off);
  }
  number_byte_binary_ = label<int>("NBB");
  if(number_line_ < 0 || number_sample_ < 0 || number_band_ < 0 ||
     number_line_binary_ < 0 || number_byte_binary_ < 0) {
    Exception e;
    e << "Trouble reading the VICAR label of file " << fname_.description()
      << ": NL, NS, NB, NLB and NBB can't be negative (NL=" << number_line_
      << " NS=" << number_sample_ << " NB=" << number_band_
      << " NLB=" << number_line_binary_ << " NBB=" << number_byte_binary_
      << ")";
    throw e;
  }

  //-----------------------------------------------------------------------
  /// Don't currently support binary labels that aren't even multiple of
  /// pixel size,
  //-----------------------------------------------------------------------

  if(number_byte_binary_ % byte_per_pixel != 0) {
    Exception e;
    e << "VicarLiteFile doesn't support binary labels with the number of "
      << "bytes not an even multiple of the byte_per_pixel."
      << "The file " << file_name()
      << " has the label NBB=" << number_byte_binary_
      << " and bytes per pixel=" << byte_per_pixel
      << ". Note the full VicarFile (which "
      << "depends on the VICAR RTL) does support this.";
    throw e;
  }
  number_sample_binary_ = number_byte_binary_ / byte_per_pixel;

  //-----------------------------------------------------------------------
  // Check if there are any more labels at the end of the file. If there
  // are, add this to label_data and reprocess the full list.
  //-----------------------------------------------------------------------

  if(label_["EOL"] == "1") {
    // 64 bit: the int product overflowed for a file over 2 GB
    const std::int64_t data_size =
        static_cast<std::int64_t>(number_line_) *
        (static_cast<std::int64_t>(number_sample_) * byte_per_pixel +
         number_byte_binary_) *
        number_band_;
    const std::int64_t eol_pos = data_offset_ + data_size;
    if(data_size < 0 ||
       std::cmp_greater(eol_pos, std::filesystem::file_size(fname_.resolved())))
      throw Exception("Trouble reading the VICAR label of file " +
                      fname_.description() +
                      ": the file ends before its EOL label");
    f_->seekg(eol_pos, std::ios_base::beg);
    int trash;
    label_data += read_label(trash);
    label_.clear();
    prop_set_.clear();
    process_label(label_data);
  }

  //-----------------------------------------------------------------------
  // Close file so we don't need to worry about interference with the
  // memory map
  //-----------------------------------------------------------------------

  f_.reset();

  //-----------------------------------------------------------------------
  // Determine endianess of data, and if it doesn't match that of this
  // system then set swap_needed_ to true. Integer data use INTFMT and
  // real data REALFMT (bug hunt finding 182: real data took INTFMT's
  // order). A file with no REALFMT keeps the old behavior, the order of
  // INTFMT.
  //-----------------------------------------------------------------------

#ifdef WORDS_BIGENDIAN
  const bool host_big_endian = true;
#else
  const bool host_big_endian = false;
#endif
  std::string intfmt = "LOW";
  if(has_label("INTFMT"))
    intfmt = (*label_.find("INTFMT")).second;
  if(intfmt != "LOW" && intfmt != "HIGH")
    throw Exception("Unrecognized intfmt " + intfmt + " in file " +
                    file_name());
  if(type_ == VICAR_FLOAT || type_ == VICAR_DOUBLE) {
    std::string realfmt = (intfmt == "LOW" ? "RIEEE" : "IEEE");
    if(has_label("REALFMT"))
      realfmt = (*label_.find("REALFMT")).second;
    if(realfmt == "RIEEE")
      swap_needed_ = host_big_endian;
    else if(realfmt == "IEEE")
      swap_needed_ = !host_big_endian;
    else
      // VAX floating point, which this class doesn't convert. Refuse
      // the file, so vicar_open falls back to the VICAR library
      // (finding 135).
      throw Exception("VicarLiteFile can't read real data with REALFMT " +
                      realfmt + " (file " + file_name() +
                      "); use VicarFile or VicarRasterImage");
  } else
    swap_needed_ = (intfmt == "HIGH") != host_big_endian;

  //-----------------------------------------------------------------------
  // Memory map data.
  //-----------------------------------------------------------------------

  // Storage order of the band, line, sample and byte ranks, fastest
  // varying first (the same convention as blitz's ordering).
  blitz::GeneralArrayStorage<4> storage;
  std::string ord = "BSQ";
  if(has_label("ORG"))
    ord = (*label_.find("ORG")).second;
  if(ord == "BSQ")
    storage.ordering() = blitz::TinyVector<int, 4>(3, 2, 1, 0);
  else if(ord == "BIL")
    storage.ordering() = blitz::TinyVector<int, 4>(3, 2, 0, 1);
  else if(ord == "BIP")
    storage.ordering() = blitz::TinyVector<int, 4>(3, 0, 2, 1);
  else
    throw Exception("Unrecognized order " + ord + " in file " + file_name());
  // We can't actually read compressed data, although it can be useful
  // to look at the labels. If the data is compressed, punt for now.
  // We might do something more sophisticated in the future.
  if(!has_label("COMPRESS") || label_["COMPRESS"] == "NONE") {
    is_compressed_ = false;
    data_raw = std::make_shared<MemoryMapArray<char, 4>>(
        fname_.resolved(),
        blitz::shape(number_band(), number_line(),
                     number_sample() + number_sample_binary_, byte_per_pixel),
        (Access == READ ? MemoryMapArray<char, 4>::READ
                        : MemoryMapArray<char, 4>::UPDATE),
        data_offset(), storage);
  } else {
    is_compressed_ = true;
  }
}

//-----------------------------------------------------------------------
/// Create a new VICAR file with the given size.
//-----------------------------------------------------------------------

VicarLiteFile::VicarLiteFile(const std::string& Fname, int Number_line,
                             int Number_sample, const std::string& UNUSED(Type))
  : access_(VicarLiteFile::WRITE), fname_(Fname, true),
    number_line_(Number_line), number_sample_(Number_sample)
{
  throw Exception("Not implemented yet");
}

//-----------------------------------------------------------------------
/// Read in the label from the current f_ position. Optionally set
//-----------------------------------------------------------------------

std::string VicarLiteFile::read_label(int& lblsize)
{
  // Errors name the file. Unchecked, a file that isn't VICAR (empty, cut
  // off in its label, a directory, a text file, a bad LBLSIZE) gave a
  // stream or std::string error, or read past the first word (Phase 10
  // finding 27).
  auto bad_label = [&](const std::string& Why) {
    return Exception("Trouble reading the VICAR label of file " +
                     fname_.description() + ": " + Why);
  };
  try {
    //---------------------------------------------------------------------
    // Read in label size.
    //---------------------------------------------------------------------

    // Bounded: a large file with no white space was read whole first
    std::string t;
    (*f_) >> std::setw(64) >> t;
    const std::string_view key = "LBLSIZE=";
    if(!t.starts_with(key))
      throw bad_label("it doesn't start with LBLSIZE=");
    try {
      lblsize = parse_int(t.substr(key.size()));
    } catch(const Exception&) {
      throw bad_label("it has " + t);
    }
    const auto pos = static_cast<std::uintmax_t>(f_->tellg());
    const std::uintmax_t fsize = std::filesystem::file_size(fname_.resolved());
    if(lblsize <= static_cast<int>(t.size()) ||
       pos + (static_cast<std::uintmax_t>(lblsize) - t.size()) > fsize)
      throw bad_label("LBLSIZE=" + std::to_string(lblsize) +
                      " doesn't fit the file (" + std::to_string(fsize) +
                      " bytes)");

    //---------------------------------------------------------------------
    // Read in labels.
    //---------------------------------------------------------------------

    std::string label_data(static_cast<std::size_t>(lblsize) - t.size(), '\0');
    f_->read(label_data.data(),
             static_cast<std::streamsize>(label_data.size()));
    return label_data;
  } catch(const std::ios_base::failure& e) {
    throw bad_label(f_->eof() ? "the file ends in the label" : e.what());
  } catch(const std::filesystem::filesystem_error& e) {
    throw bad_label(e.what());
  }
}

//-----------------------------------------------------------------------
/// Function to doing tokens.
//-----------------------------------------------------------------------

class TokenizerFunction {
public:
  void reset() {}
  template<typename InputIterator, typename Token>
  bool operator()(InputIterator& next, InputIterator end, Token& tok)
  {
    bool inquote = false;
    tok = Token();
    if(next == end)
      return false;
    while((*next == ' ' || *next == '=' || *next == '\0') && next != end)
      ++next;
    for(; next != end; ++next) {
      if(*next == '\'')
        inquote = (inquote ? false : true);
      else if(!inquote && (*next == ' ' || *next == '=' || *next == '\0'))
        return true;
      else
        tok += *next;
    }
    return (tok.size() != 0);
  }
};

//-----------------------------------------------------------------------
/// Process labels. This is just a string of keyword=value, where
/// value might have "'" around it. We store the results in label_.
/// We also handle properties, this are stored in label_ as the string
/// "<property name> <keyword>", but are otherwise handled as labels.
/// We fill in the set prop_set_ also.
//-----------------------------------------------------------------------

void VicarLiteFile::process_label(const std::string& label)
{
  //-----------------------------------------------------------------------
  // Break into tokens. When this is done, we'll read things as <key>,
  // <value>, and then repeat. Spaces separate key/value pairs, and "="
  // separates key and value. We need to be careful about "'", anything
  // is allowed between these two values.
  //-----------------------------------------------------------------------

  std::string prop;
  using tok_type = boost::tokenizer<TokenizerFunction>;
  TokenizerFunction tf;
  tok_type tok(label, tf);
  for(tok_type::iterator i = tok.begin(); i != tok.end();) {
    std::string k = *i++;
    if(i != tok.end()) {
      std::string v = *i++;
      if(k == "PROPERTY") { // Starting a new property
        prop_set_.insert(v);
        prop = v + " ";
      } else if(k == "TASK") { // End of  property section
        prop = "";
      } else {
        label_[prop + k] = v;
      }
    }
  }
}

//-----------------------------------------------------------------------
/// True if GTRASTERTYPEGEOKEY says pixel is point (and we aren't
/// forcing pixel is area).
//-----------------------------------------------------------------------

bool VicarLiteFile::raster_is_point() const
{
  if(force_area_pixel_ || !has_label("GEOTIFF GTRASTERTYPEGEOKEY"))
    return false;
  int rt_id = geokey_code(label<std::string>("GTRASTERTYPEGEOKEY", "GEOTIFF"),
                          "GTRASTERTYPEGEOKEY", fname_.description());
  return rt_id == 2; // RasterPixelIsPoint
}

//-----------------------------------------------------------------------
/// Read metadata for MapInfo.
//-----------------------------------------------------------------------

MapInfo VicarLiteFile::map_info() const
{
  using std::string;
  if(property().count("GEOTIFF") != 1)
    throw Exception("File " + fname_.description() +
                    " doesn't contain the GEOTIFF property needed for MapInfo");
  int projection_id = geokey_code(label<string>("GTMODELTYPEGEOKEY", "GEOTIFF"),
                                  "GTMODELTYPEGEOKEY", fname_.description());
  if(projection_id != 2)
#ifdef USE_VICAR_OGR
    return vlogr.from_vicar(*this);
#else
    throw Exception(
        "Right now, only Geographic projections are supported. File " +
        fname_.description() + " had projection " +
        label<string>("GTMODELTYPEGEOKEY", "GEOTIFF"));
#endif
  if(has_label("GEOTIFF GEOGELLIPSOIDGEOKEY")) {
    int ellipsoid_id =
        geokey_code(label<string>("GEOGELLIPSOIDGEOKEY", "GEOTIFF"),
                    "GEOGELLIPSOIDGEOKEY", fname_.description());
    if(ellipsoid_id != 7030)
#ifdef USE_VICAR_OGR
      return vlogr.from_vicar(*this);
#else
      throw Exception(
          "Right now, only WGS-84 reference ellipsoid is supported. File " +
          fname_.description() + " had reference ellipsoid " +
          label<string>("GTMODELTYPEGEOKEY", "GEOTIFF"));
#endif
  } else if(has_label("GEOTIFF GEOGRAPHICTYPEGEOKEY")) {
    int geo_id = geokey_code(label<string>("GEOGRAPHICTYPEGEOKEY", "GEOTIFF"),
                             "GEOGRAPHICTYPEGEOKEY", fname_.description());
    if(geo_id != 4326)
#ifdef USE_VICAR_OGR
      return vlogr.from_vicar(*this);
#else
      throw Exception(
          "Right now, only WGS-84 reference ellipsoid is supported. File " +
          fname_.description() + " had reference ellipsoid " +
          label<string>("GEOGRAPHICTYPEGEOKEY", "GEOTIFF"));
#endif
  } else {
    throw Exception(
        "Must have GEOGELLIPSOIDGEOKEY or GEOGRAPHICTYPEGEOKEY. File" +
        fname_.description());
  }
  if(has_label("GEOTIFF MODELTRANSFORMATIONTAG")) {
    std::vector<double> t1 =
        tag_values(label<string>("MODELTRANSFORMATIONTAG", "GEOTIFF"), 16,
                   "MODELTRANSFORMATIONTAG", fname_.description());
    std::array<std::array<double, 4>, 4> a{};
    std::size_t k = 0;
    for(auto& row : a)
      for(double& v : row)
        v = t1[k++];
    if(fabs(a[0][2]) > 1e-8 || fabs(a[1][2]) > 1e-8 || fabs(a[2][0]) > 1e-8 ||
       fabs(a[2][1]) > 1e-8 || fabs(a[2][2]) > 1e-8 || fabs(a[2][3]) > 1e-8 ||
       fabs(a[3][0]) > 1e-8 || fabs(a[3][1]) > 1e-8 || fabs(a[3][2]) > 1e-8)
      throw Exception("We don't work with 3-D data for file " +
                      fname_.description());
    blitz::Array<double, 1> param(6);
    param = a[0][3], a[0][0], a[0][1], a[1][3], a[1][0], a[1][1];
    // Pixel is point: the matrix maps pixel centres, MapInfo the
    // upper left corner of a pixel, so move half a pixel in each
    // direction (bug hunt finding 129: this was ignored here, as the
    // VICAR library and GDAL don't).
    bool is_point = raster_is_point();
    if(is_point) {
      param(0) -= 0.5 * (param(1) + param(2));
      param(3) -= 0.5 * (param(4) + param(5));
    }
    MapInfo res(std::shared_ptr<CoordinateConverter>(new GeodeticConverter),
                param, number_sample(), number_line(), is_point);
    return res;
  }
  std::vector<double> t1 =
      tag_values(label<string>("MODELTIEPOINTTAG", "GEOTIFF"), 6,
                 "MODELTIEPOINTTAG", fname_.description());
  const double samp = t1[0], line = t1[1], h1 = t1[2], h2 = t1[5];
  double lon = t1[3], lat = t1[4];
  if(fabs(h1) > 1e-8 || fabs(h2) > 1e-8)
    throw Exception("We don't work with 3-D data for file " +
                    fname_.description());
  std::vector<double> t2 =
      tag_values(label<string>("MODELPIXELSCALETAG", "GEOTIFF"), 2,
                 "MODELPIXELSCALETAG", fname_.description());
  double lon_scale = t2[0], lat_scale = t2[1];
  lat_scale *= -1; // Convention of lat_scale in GeoTiff
  // is opposite of ours.
  lon -= lon_scale * samp;
  lat -= lat_scale * line;

  // For Geotiff, there are two ways the parameters are specified. For
  // area based pixels, the ulc is the ulc of the pixel, which is what
  // MapInfo expects. For point, the ulc given is for the center of the
  // pixel. That means we need to offset this by 1/2 pixel to match what
  // we expect in MapInfo. We check and see if the file has metadata
  // giving this information, and if so if we need to offset the pixel.
  bool is_point = raster_is_point();
  if(is_point) {
    lon -= 0.5 * lon_scale;
    lat -= 0.5 * lat_scale;
  }
  MapInfo res(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), lon,
              lat, lon + number_sample() * lon_scale,
              lat + number_line() * lat_scale, number_sample(), number_line(),
              is_point);
  return res;
}

//-----------------------------------------------------------------------
/// Set metadata for MapInfo.
//-----------------------------------------------------------------------

void VicarLiteFile::map_info(const MapInfo& UNUSED(M))
{
  throw Exception("Not implemented yet");
}

//-----------------------------------------------------------------------
/// Return true if the file has a GEOTIFF label in it, indicating it
/// has map information.
//-----------------------------------------------------------------------

bool VicarLiteFile::has_map_info() const
{
  if(!(has_label("GEOTIFF MODELTRANSFORMATIONTAG") ||
       has_label("GEOTIFF MODELTIEPOINTTAG")))
    return false;
  // We *probably* have a map info, but VICAR can write out some
  // seriously mangled metadata. Try to actually read the map_info,
  // and if this fails we'll just say we don't have mapinfo
  try {
    map_info();
    return true;
  } catch(...) {
    // Any failure reading the map info means we don't have one.
  }
  return false;
}

//-----------------------------------------------------------------------
/// Return true if the file has a NITF_CETAG label in it, indicating it
/// has RPC information.
//-----------------------------------------------------------------------

bool VicarLiteFile::has_rpc() const
{
  return (has_label("GEOTIFF NITF_CETAG"));
}

//-----------------------------------------------------------------------
/// Return true if the file has a RSM_NITF_FILE or RSM_XML_FILE label
/// in it, indicating it has RSM information.
//-----------------------------------------------------------------------

bool VicarLiteFile::has_rsm() const
{
  return (has_label("GEOTIFF RSM_NITF_FILE") ||
          has_label("GEOTIFF RSM_XML_FILE"));
}

//-----------------------------------------------------------------------
/// Return true if the file has a GLAS_GFM_NITF_FILE or GLAS_GFM_XML_FILE label
/// in it, indicating it has GLAS/GFM information.
//-----------------------------------------------------------------------

bool VicarLiteFile::has_igc_glas_gfm() const
{
  return (has_label("GEOTIFF GLAS_GFM_NITF_FILE") ||
          has_label("GEOTIFF GLAS_GFM_XML_FILE"));
}

//-----------------------------------------------------------------------
/// Read metadata for Rpc.
//-----------------------------------------------------------------------

Rpc VicarLiteFile::rpc() const
{
  using std::string;
  string g = "GEOTIFF";
  Rpc res;
  std::string cetag = label<string>("NITF_CETAG", g);
  if(cetag == "RPC00B")
    res.rpc_type = Rpc::RPC_B;
  else if(cetag == "RPC00A")
    res.rpc_type = Rpc::RPC_A;
  else
    throw MetadataMissing("Don't recognize value of NITF_CETAG");
  if(has_label(g + " NAIF_CODE"))
    res.naif_code(label<int>("NAIF_CODE", g));
  res.line_offset = parse_double(label<string>("RPC_FIELD4", g).c_str());
  res.sample_offset = parse_double(label<string>("RPC_FIELD5", g).c_str());
  res.latitude_offset = parse_double(label<string>("RPC_FIELD6", g).c_str());
  res.longitude_offset = parse_double(label<string>("RPC_FIELD7", g).c_str());
  res.height_offset = parse_double(label<string>("RPC_FIELD8", g).c_str());
  res.line_scale = parse_double(label<string>("RPC_FIELD9", g).c_str());
  res.sample_scale = parse_double(label<string>("RPC_FIELD10", g).c_str());
  res.latitude_scale = parse_double(label<string>("RPC_FIELD11", g).c_str());
  res.longitude_scale = parse_double(label<string>("RPC_FIELD12", g).c_str());
  res.height_scale = parse_double(label<string>("RPC_FIELD13", g).c_str());
  // The error terms (finding 129: they were always read as 0). VicarFile
  // writes them; a file without them gets 0.
  res.error_bias = 0.0;
  res.error_random = 0.0;
  if(has_label(g + " RPC_FIELD2"))
    res.error_bias = parse_double(label<string>("RPC_FIELD2", g).c_str());
  if(has_label(g + " RPC_FIELD3"))
    res.error_random = parse_double(label<string>("RPC_FIELD3", g).c_str());
  for(int i = 1; i <= 20; ++i) {
    std::string is = std::to_string(i);
    res.line_numerator[static_cast<std::size_t>(i - 1)] =
        parse_double(label<string>("RPC_FIELD14" + is, g).c_str());
    res.line_denominator[static_cast<std::size_t>(i - 1)] =
        parse_double(label<string>("RPC_FIELD15" + is, g).c_str());
    res.sample_numerator[static_cast<std::size_t>(i - 1)] =
        parse_double(label<string>("RPC_FIELD16" + is, g).c_str());
    res.sample_denominator[static_cast<std::size_t>(i - 1)] =
        parse_double(label<string>("RPC_FIELD17" + is, g).c_str());
  }
  return res;
}

//-----------------------------------------------------------------------
/// Read metadata for Rsm. Note we store this as a separate detached
/// file in either NITF or boost serialization XML format. The VICAR
/// file then has a pointer to the file. The pointer just has a file
/// name, it is assumed the file is in the same directory as the VICAR
/// file.
//-----------------------------------------------------------------------

std::shared_ptr<Rsm> VicarLiteFile::rsm() const
{
  std::string fname;
  if(has_label("GEOTIFF RSM_NITF_FILE"))
    fname = label<std::string>("RSM_NITF_FILE", "GEOTIFF");
  else
    fname = label<std::string>("RSM_XML_FILE", "GEOTIFF");
  std::filesystem::path p(fname_.resolved());
  std::filesystem::path dir = p.parent_path();
  int naif_code = CoordinateConverter::EARTH_NAIF_CODE;
  if(has_label("GEOTIFF NAIF_CODE"))
    naif_code = label<int>("NAIF_CODE", "GEOTIFF");
  if(has_label("GEOTIFF RSM_NITF_FILE"))
    return rsm_read_nitf((dir / fname).string(), naif_code);
  // Boost already stores naif code, so we don't need to set it
  return serialize_read<Rsm>((dir / fname).string());
}

//-----------------------------------------------------------------------
/// Read metadata for GLAS/GFM. Note we store this as a separate detached
/// file in either NITF or boost serialization XML format. The VICAR
/// file then has a pointer to the file. The pointer just has a file
/// name, it is assumed the file is in the same directory as the VICAR
/// file.
//-----------------------------------------------------------------------

std::shared_ptr<ImageGroundConnection> VicarLiteFile::igc_glas_gfm() const
{
  std::string fname;
  if(has_label("GEOTIFF GLAS_GFM_NITF_FILE"))
    fname = label<std::string>("GLAS_GFM_NITF_FILE", "GEOTIFF");
  else
    fname = label<std::string>("GLAS_GFM_XML_FILE", "GEOTIFF");
  std::filesystem::path p(fname_.resolved());
  std::filesystem::path dir = p.parent_path();
  int naif_code = CoordinateConverter::EARTH_NAIF_CODE;
  if(has_label("GEOTIFF NAIF_CODE"))
    naif_code = label<int>("NAIF_CODE", "GEOTIFF");
  if(has_label("GEOTIFF GLAS_GFM_NITF_FILE"))
    return glas_gfm_read_nitf((dir / fname).string(), naif_code);
  // Boost already stores naif code, so we don't need to set it
  return serialize_read<ImageGroundConnection>((dir / fname).string());
}
