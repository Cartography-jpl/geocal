#include "geocal_build_config.h"
#include <format>
#include <array>
#include <string_view>
#include <charconv>
#include "string_to_number.h"
#include "vicar_file.h"
#include "raster_multifile.h"
#include "c_locale_guard.h"
#ifdef HAVE_GDAL
#include "vicar_ogr.h"
#endif
#include "geocal_exception.h"
#include "geocal_serialize_support.h"
#include "serialize_function.h"
#include "simple_dem.h"
#include "rsm_nitf.h"
#include <cstdint>
#include <memory>
#include <string>
#include <filesystem>
#undef EQUAL
#ifdef HAVE_VICAR_RTL
#include <zvproto.h>
#include <errdefs.h>
#include <defines.h>
// Prototype is not declared in zvproto.h
extern "C" {
int v2_deactivate_a_unit(int unit);
}

namespace {
//-----------------------------------------------------------------------
/// Frees a VICAR unit when a constructor or open_unit throws after the
/// unit was made (P16 S30: the unit leaked, and after a few thousand
/// failed opens zvunit refused every file). Set opened after zvopen
/// succeeds, done when everything did.
//-----------------------------------------------------------------------

struct VicarUnitGuard {
  explicit VicarUnitGuard(int& Unit) : unit(Unit) {}
  VicarUnitGuard(const VicarUnitGuard&) = delete;
  VicarUnitGuard& operator=(const VicarUnitGuard&) = delete;
  ~VicarUnitGuard()
  {
    if(done || unit == -1)
      return;
    int u = unit;
    unit = -1;
    if(opened)
      zvclose(u, "CLOS_ACT", "FREE", NULL);
    else
      v2_deactivate_a_unit(u);
  }
  int& unit;
  bool opened = false;
  bool done = false;
};
} // namespace
#endif
#include <fstream>
#include <sstream>
#include <iomanip>
#include <iostream>

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void VicarFile::save(Archive& ar,
                     [[maybe_unused]] const unsigned int version) const
{
  // The name to write for this archive (ArchivePath::save_name).
  std::string fname = fname_.save_name();
  ar& GEOCAL_NVP2("fname", fname) & GEOCAL_NVP_(force_area_pixel) &
      GEOCAL_NVP_(access);
}

template<class Archive>
void VicarFile::load(Archive& ar, [[maybe_unused]] const unsigned int version)
{
  std::string fname;
  ar& GEOCAL_NVP2("fname", fname) & GEOCAL_NVP_(force_area_pixel) &
      GEOCAL_NVP_(access);
  // Relative to the archive's directory, not the current one.
  fname_ = ArchivePath(fname, true);
  unit_ = -1;
  unit_ = file_name_to_unit(fname_.resolved());
  open_unit();
}

template<class Archive>
void VicarFile::serialize(Archive& ar, const unsigned int version)
{
  GEOCAL_GENERIC_BASE(VicarFile);
  GEOCAL_SPLIT_SAVE_LOAD(ar, version);
}

GEOCAL_IMPLEMENT(VicarFile);
#endif

std::atomic<int> VicarFile::instance{1};

#ifdef HAVE_GDAL
namespace {
VicarOgr vogr;
} // namespace
#endif

//-----------------------------------------------------------------------
/// The VICAR library overflows a buffer (and aborts the process) for a
/// file or parameter name of 2048 characters or more: check before
/// giving it one.
//-----------------------------------------------------------------------

#ifdef HAVE_VICAR_RTL
namespace {
void vicar_name_check(const std::string& Name)
{
  if(Name.size() >= 2048)
    throw Exception("VICAR name too long (2048 characters or more): " +
                    Name.substr(0, 100) + "...");
}

//-----------------------------------------------------------------------
/// A label property name is copied into a buffer of MAX_STRING_SIZE
/// (132) characters: a longer one overflowed it and aborted the process
/// (Phase 10 finding 4; 137 aborts here).
//-----------------------------------------------------------------------

void vicar_property_check(const std::string& Property)
{
  if(Property.size() > MAX_STRING_SIZE)
    throw Exception("VICAR label property name longer than " +
                    std::to_string(MAX_STRING_SIZE) +
                    " characters: " + Property.substr(0, 100) + "...");
}
} // namespace
#endif

//-----------------------------------------------------------------------
/// Return a VICAR unit number that is tied to the given file name.
//-----------------------------------------------------------------------

int VicarFile::file_name_to_unit(const std::string& Fname)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  vicar_name_check(Fname);
  int res;
  int status =
      zvunit(&res, const_cast<char*>("NONEGEOCAL"), instance.fetch_add(1),
             const_cast<char*>("U_NAME"), Fname.c_str(), NULL);
  if(status != 1)
    throw VicarException(status, "Call to zvunit failed for file " + Fname);
  // Suppress copying of labels from primary input to the output file.
  zvselpi(0);
  return res;
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Determine if a given file is a VICAR file or not.
///
/// This looks for the first few characters of the file being "LBLSIZE="
//-----------------------------------------------------------------------

bool VicarFile::is_vicar_file(const std::string& Fname)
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
/// difference, it matters for may applications. Most users should
/// just ignore this value.
//-----------------------------------------------------------------------

VicarFile::VicarFile(const std::string& Fname, access_type Access,
                     bool Force_area_pixel)
  : fname_(Fname, true), force_area_pixel_(Force_area_pixel), unit_(-1),
    access_(Access)
{
  unit_ = file_name_to_unit(fname_.resolved());
  open_unit();
}

#ifdef HAVE_VICAR_RTL
// The VICAR RTL only compresses integer data. Writing compressed REAL or
// DOUB data crashes the RTL (a segmentation fault in compress_writ_rec),
// so refuse it up front.
namespace {
void check_compression_type(const std::string& Type,
                            VicarFile::compression Compress)
{
  if(Compress != VicarFile::NONE && (Type == "REAL" || Type == "DOUB"))
    throw Exception("VICAR can't write compressed " + Type +
                    " data (the RTL crashes). Use BYTE, HALF or FULL, or no "
                    "compression");
}
} // namespace
#endif

//-----------------------------------------------------------------------
/// Create a new VICAR file with the given size.
//-----------------------------------------------------------------------

VicarFile::VicarFile(const std::string& Fname, int Number_line,
                     int Number_sample, const std::string& Type,
                     compression Compress)
  : fname_(Fname, true), unit_(-1), number_line_(Number_line),
    number_sample_(Number_sample), number_band_(1), access_(WRITE)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  check_compression_type(Type, Compress);
  unit_ = file_name_to_unit(fname_.resolved());
  VicarUnitGuard guard(unit_);
  int status;
  switch(Compress) {
  case NONE:
    status = zvopen(unit(), "OP", "WRITE", "U_NL", Number_line, "U_NS",
                    Number_sample, "O_FORMAT", Type.c_str(), "U_FORMAT",
                    Type.c_str(), NULL);
    break;
  case BASIC:
    status = zvopen(unit(), "OP", "WRITE", "U_NL", Number_line, "U_NS",
                    Number_sample, "O_FORMAT", Type.c_str(), "U_FORMAT",
                    Type.c_str(), "COMPRESS", "BASIC", NULL);
    break;
  case BASIC2:
    status = zvopen(unit(), "OP", "WRITE", "U_NL", Number_line, "U_NS",
                    Number_sample, "O_FORMAT", Type.c_str(), "U_FORMAT",
                    Type.c_str(), "COMPRESS", "BASIC2", NULL);
    break;
  default:
    throw Exception("Unrecognized compression type");
  }
  if(status != 1)
    throw VicarException(status, "Call to zvopen failed for file " +
                                     fname_.description());
  guard.opened = true;
  set_type(Type);
  guard.done = true;
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Create a new VICAR file with the given size.
//-----------------------------------------------------------------------

VicarFile::VicarFile(const std::string& Fname, int Number_line,
                     int Number_sample, int Number_band,
                     const std::string& Type, const std::string& Org,
                     compression Compress)
  : fname_(Fname, true), unit_(-1), number_line_(Number_line),
    number_sample_(Number_sample), number_band_(Number_band), access_(WRITE)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  if(Org == "BIP")
    throw Exception(
        "Note that BIP doesn't seem to currently work. This hasn't been worth "
        "fixing, so we'll need to fix it only if you actually need BIP");
  check_compression_type(Type, Compress);
  unit_ = file_name_to_unit(fname_.resolved());
  VicarUnitGuard guard(unit_);
  int status;
  switch(Compress) {
  case NONE:
    status = zvopen(unit(), "OP", "WRITE", "U_NL", Number_line, "U_NS",
                    Number_sample, "U_NB", Number_band, "U_ORG", Org.c_str(),
                    "O_FORMAT", Type.c_str(), "U_FORMAT", Type.c_str(), NULL);
    break;
  case BASIC:
    status = zvopen(unit(), "OP", "WRITE", "U_NL", Number_line, "U_NS",
                    Number_sample, "U_NB", Number_band, "U_ORG", Org.c_str(),
                    "O_FORMAT", Type.c_str(), "U_FORMAT", Type.c_str(),
                    "COMPRESS", "BASIC", NULL);
    break;
  case BASIC2:
    status = zvopen(unit(), "OP", "WRITE", "U_NL", Number_line, "U_NS",
                    Number_sample, "U_NB", Number_band, "U_ORG", Org.c_str(),
                    "O_FORMAT", Type.c_str(), "U_FORMAT", Type.c_str(),
                    "COMPRESS", "BASIC2", NULL);
    break;
  default:
    throw Exception("Unrecognized compression type");
  }
  if(status != 1)
    throw VicarException(status, "Call to zvopen failed for file " +
                                     fname_.description());
  guard.opened = true;
  set_type(Type);
  guard.done = true;
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Initialize type_ from the string.
//-----------------------------------------------------------------------

void VicarFile::set_type(const std::string& Type)
{
  if(Type == "BYTE")
    type_ = VICAR_BYTE;
  else if(Type == "HALF")
    type_ = VICAR_HALF;
  else if(Type == "FULL")
    type_ = VICAR_FULL;
  else if(Type == "REAL")
    type_ = VICAR_FLOAT;
  else if(Type == "DOUB")
    type_ = VICAR_DOUBLE;
  else
    throw Exception("Unrecognized type");
}

//-----------------------------------------------------------------------
/// Create a new VICAR file with the given size. Use the VICAR Name
/// and Instance input (so for example, "INP" and 2 is the second INP
/// file passed to a VICAR program.
//-----------------------------------------------------------------------

VicarFile::VicarFile(int Instance, int Number_line, int Number_sample,
                     int Number_band, const std::string& Type,
                     const std::string& Name, const std::string& Org,
                     compression Compress)
  : unit_(-1), number_line_(Number_line), number_sample_(Number_sample),
    number_band_(Number_band), access_(WRITE)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  if(Org == "BIP")
    throw Exception(
        "Note that BIP doesn't seem to currently work. This hasn't been worth "
        "fixing, so we'll need to fix it only if you actually need BIP");
  vicar_name_check(Name);
  int status = zvunit(&unit_, const_cast<char*>(Name.c_str()), Instance, NULL);
  fname_ =
      ArchivePath::not_path(Name + " Instance: " + std::to_string(Instance));
  if(status != 1)
    throw VicarException(status, "Call to zvunit failed for file " +
                                     fname_.description());
  VicarUnitGuard guard(unit_);
  switch(Compress) {
  case NONE:
    status =
        zvopen(unit(), "OP", "WRITE", "U_NL", Number_line, "U_NS",
               Number_sample, "O_FORMAT", Type.c_str(), "U_NB", Number_band,
               "U_ORG", Org.c_str(), "U_FORMAT", Type.c_str(), NULL);
    break;
  case BASIC:
    status = zvopen(unit(), "OP", "WRITE", "U_NL", Number_line, "U_NS",
                    Number_sample, "O_FORMAT", Type.c_str(), "U_NB",
                    Number_band, "U_ORG", Org.c_str(), "U_FORMAT", Type.c_str(),
                    "COMPRESS", "BASIC", NULL);
    break;
  case BASIC2:
    status = zvopen(unit(), "OP", "WRITE", "U_NL", Number_line, "U_NS",
                    Number_sample, "O_FORMAT", Type.c_str(), "U_NB",
                    Number_band, "U_ORG", Org.c_str(), "U_FORMAT", Type.c_str(),
                    "COMPRESS", "BASIC2", NULL);
    break;
  default:
    throw Exception("Unrecognized compression type");
  }

  if(status != 1)
    throw VicarException(status, "Call to zvopen failed for file " +
                                     fname_.description());
  guard.opened = true;
  set_type(Type);
  guard.done = true;
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Open a file, using the VICAR Name and Instance input (so for
/// example, "INP" and 2 is the second INP file passed to a VICAR program.
//-----------------------------------------------------------------------

VicarFile::VicarFile(int Instance, access_type Access, const std::string& Name)
  : unit_(-1), access_(Access)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  vicar_name_check(Name);
  int status = zvunit(&unit_, const_cast<char*>(Name.c_str()), Instance, NULL);
  fname_ =
      ArchivePath::not_path(Name + " Instance: " + std::to_string(Instance));
  if(status != 1)
    throw VicarException(status, "Call to zvunit failed for file " +
                                     fname_.description());
  open_unit();
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Once a unit has been generated, open the file and process the
/// labels.
//-----------------------------------------------------------------------

void VicarFile::open_unit()
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  std::string a =
      (access_ == READ ? "READ" : (access_ == UPDATE ? "UPDATE" : "WRITE"));
  VicarUnitGuard guard(unit_);
  int status = zvopen(unit(), "OP", a.c_str(), NULL);
  if(status != 1)
    throw VicarException(status, "Call to zvopen failed for file " +
                                     fname_.description());
  guard.opened = true;

  // Property is a nesting of labels. Because it is convenient, we store
  // regular labels and nested labels together in label_type_ and
  // label_nelement_. This is because other than the nesting and a
  // slightly different call sequence, these get treated the same.

  // First, get a list of all properties.
  int nprop = 1;
  int ulen = MAX_LABEL_KEY_SIZE + 1;
  std::vector<char> buf(static_cast<size_t>(ulen) *
                        static_cast<std::size_t>(nprop));
  int npropret;
  status =
      zlpinfo(unit(), &buf[0], &nprop, "NRET", &npropret, "ULEN", ulen, NULL);
  if(status != 1)
    throw VicarException(status, "Call to zlpinfo failed");
  nprop = (npropret > 0 ? npropret : 1);
  buf.resize(static_cast<size_t>(ulen) * static_cast<std::size_t>(nprop));
  status = zlpinfo(unit(), &buf[0], &nprop, "ULEN", ulen, NULL);
  if(status != 1)
    throw VicarException(status, "Call to zlpinfo failed");
  std::vector<std::string> prop_list;
  prop_list.reserve(static_cast<std::size_t>(nprop));
  for(int i = 0; i < nprop; ++i)
    prop_list.emplace_back(
        &buf[static_cast<size_t>(i) * static_cast<std::size_t>(ulen)]);
  prop_set_.insert(prop_list.begin(), prop_list.end());
  std::string prop;
  std::vector<std::string>::const_iterator next_prop = prop_list.begin();
  while(status == 1) {
    std::array<char, MAX_LABEL_KEY_SIZE + 1> key{};
    std::array<char, 9> format{};
    int maxlength, nelement;
    status =
        zlninfo(unit(), key.data(), format.data(), &maxlength, &nelement, NULL);
    if(status == 1) { // Error handling after this loop
      std::string f(format.data());
      std::string k(key.data());
      if(k == "PROPERTY") // Starting a new property.
        prop = *next_prop++ + " ";
      else if(k == "TASK") // End of property section
        prop = "";
      else {
        k.insert(0, prop);
        if(f == "INT")
          label_type_[k] = VicarFile::VICAR_INT;
        else if(f == "REAL")
          label_type_[k] = VicarFile::VICAR_REAL;
        else if(f == "STRING") {
          label_type_[k] = VicarFile::VICAR_STRING;
          label_maxlength_[k] = maxlength;
        } else
          throw Exception("Unrecognized label type " + f + " found in file " +
                          fname_.description());
        label_nelement_[k] = nelement;
      }
    }
  }
  if(status != END_OF_LABEL)
    throw VicarException(status,
                         "zlninfo failed for file " + fname_.description());
  number_line_ = label<int>("NL");
  number_sample_ = label<int>("NS");
  number_band_ = label<int>("NB");
  set_type(label<std::string>("FORMAT"));
  // zvread copies a whole record (RECSIZE bytes, less the binary prefix
  // NBB) into a buffer geocal sizes from NS and FORMAT (NB for BIP). A
  // label whose RECSIZE is larger made it write past the buffer (finding
  // 79), so the label must agree with itself.
  {
    int pixel_size = 1;
    switch(type_) {
    case VICAR_BYTE:
      pixel_size = 1;
      break;
    case VICAR_HALF:
      pixel_size = 2;
      break;
    case VICAR_FULL:
    case VICAR_FLOAT:
      pixel_size = 4;
      break;
    case VICAR_DOUBLE:
      pixel_size = 8;
      break;
    }
    const bool bip = (label<std::string>("ORG") == "BIP");
    const std::int64_t n1 = (bip ? number_band_ : number_sample_);
    const std::int64_t nbb = label<int>("NBB");
    const std::int64_t recsize = label<int>("RECSIZE");
    if(recsize != nbb + n1 * pixel_size) {
      Exception e;
      e << "VICAR file " << fname_.description() << " has RECSIZE " << recsize
        << ", which isn't NBB " << nbb << " plus " << (bip ? "NB " : "NS ")
        << n1 << " times the " << pixel_size << " bytes of a "
        << label<std::string>("FORMAT") << " pixel (" << nbb + n1 * pixel_size
        << ")";
      // guard frees the unit: no destructor runs for a constructor
      // that throws
      throw e;
    }
  }
  guard.done = true;
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Destructor, closes file.
//-----------------------------------------------------------------------

VicarFile::~VicarFile()
{
  // A destructor can't throw. Call close() first to get its errors.
  try {
    close();
  } catch(const std::exception& e) {
    std::cerr << "Error closing VicarFile in its destructor: " << e.what()
              << "\n";
  }
}

//-----------------------------------------------------------------------
/// Close file.
//-----------------------------------------------------------------------

void VicarFile::close()
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  if(unit() != -1) {
    int u = unit();
    int status = zvclose(u, "CLOS_ACT", "FREE", NULL);
    // The file is closed even when zvclose fails: calling zvclose again
    // on the unit (the destructor's close, say) crashes the VICAR
    // library (finding 83).
    unit_ = -1;
    if(status != 1 && status != FILE_NOT_OPEN)
      throw VicarException(status, "Call to zvclose failed for unit " +
                                       std::to_string(u) + " file name " +
                                       file_name());
  }
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Return true if the file has a GEOTIFF label in it, indicating it
/// has map information.
//-----------------------------------------------------------------------

bool VicarFile::has_map_info() const
{
  if(map_info_)
    return true;
  if(!(has_label("GEOTIFF MODELTRANSFORMATIONTAG") ||
       has_label("GEOTIFF MODELTIEPOINTTAG")))
    return false;
  // We *probably* have a map info, but VICAR can write out some
  // seriously mangled metadata. Try to actually read the map_info,
  // and if this fails we'll just say we don't have mapinfo
  try {
#ifdef HAVE_GDAL
    if(!map_info_)
      map_info_ = std::make_shared<MapInfo>(vogr.from_vicar(*this));
#else
    throw Exception(
        "The current implementation of VicarFile::map_info uses the GDAL "
        "library, which was not found during the build of this library");
#endif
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

bool VicarFile::has_rpc() const
{
  return (has_label("GEOTIFF NITF_CETAG"));
}

//-----------------------------------------------------------------------
/// Return true if the file has a RSM_NITF_FILE or RSM_XML_FILE label
/// in it, indicating it has RSM information.
//-----------------------------------------------------------------------

bool VicarFile::has_rsm() const
{
  return (has_label("GEOTIFF RSM_NITF_FILE") ||
          has_label("GEOTIFF RSM_XML_FILE"));
}

//-----------------------------------------------------------------------
/// Return true if the file has a GLAS_GFM_NITF_FILE or GLAS_GFM_XML_FILE label
/// in it, indicating it has GLAS/GFM information.
//-----------------------------------------------------------------------

bool VicarFile::has_igc_glas_gfm() const
{
  return (has_label("GEOTIFF GLAS_GFM_NITF_FILE") ||
          has_label("GEOTIFF GLAS_GFM_XML_FILE"));
}

//-----------------------------------------------------------------------
/// Read metadata for MapInfo.
//-----------------------------------------------------------------------

MapInfo VicarFile::map_info() const
{
  if(map_info_)
    return *map_info_;
  if(!has_map_info())
    throw Exception(
        "Attempt to call map_info() on a file that doesn't have it.");
  // has_map_info has the side effect of setting up map_info, so we
  // can just return this now.
  return *map_info_;
}

//-----------------------------------------------------------------------
/// Set metadata for MapInfo.
//-----------------------------------------------------------------------

void VicarFile::map_info(const MapInfo& M)
{
#ifdef HAVE_GDAL
  // Writing the labels clears map_info_ (note_label_set), so set it
  // after
  vogr.to_vicar(M, *this);
  map_info_ = std::make_shared<MapInfo>(M);
#else
  throw Exception(
      "The current implementation of VicarFile::map_info uses the GDAL "
      "library, which was not found during the build of this library");
#endif
}

//-----------------------------------------------------------------------
/// Delete a label from a file.
//-----------------------------------------------------------------------

void VicarFile::label_delete(const std::string& F, const std::string& Property)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  // VICAR labels and parameters always use "." (Phase 10 finding 11).
  CLocaleGuard c_locale;
  vicar_name_check(F);
  vicar_property_check(Property);
  int status;
  if(Property.empty()) {
    status = zldel(unit(), const_cast<char*>("SYSTEM"),
                   const_cast<char*>(F.c_str()), NULL);
    if(status != 1 && status != CANNOT_FIND_KEY)
      throw VicarException(status, "Call to zldel failed");
  } else {
    status = zldel(unit(), const_cast<char*>("PROPERTY"),
                   const_cast<char*>(F.c_str()), const_cast<char*>("PROPERTY"),
                   Property.c_str(), NULL);
    if(status != 1 && status != CANNOT_FIND_KEY && status != NO_SUCH_PROPERTY)
      throw VicarException(status, "Call to zldel failed");
  }
  note_label_delete(F, Property);
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Set the value of a label. If the label is already in the file, is
/// is deleted and replaced with this new value. Otherwise, it is
/// simply added. Optionally the label can be part of a Property.
//-----------------------------------------------------------------------

void VicarFile::label_set(const std::string& F, int Val,
                          const std::string& Property)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  // VICAR labels and parameters always use "." (Phase 10 finding 11).
  CLocaleGuard c_locale;
  vicar_name_check(F);
  vicar_property_check(Property);
  int status;
  if(Property.empty()) {
    status = zldel(unit(), const_cast<char*>("SYSTEM"),
                   const_cast<char*>(F.c_str()), NULL);
    if(status != 1 && status != CANNOT_FIND_KEY)
      throw VicarException(status, "Call to zldel failed");
    status = zladd(unit(), const_cast<char*>("SYSTEM"),
                   const_cast<char*>(F.c_str()), &Val,
                   const_cast<char*>("FORMAT"), const_cast<char*>("INT"), NULL);
    if(status != 1)
      throw VicarException(status, "Call to zladd failed");
  } else {
    status = zldel(unit(), const_cast<char*>("PROPERTY"),
                   const_cast<char*>(F.c_str()), const_cast<char*>("PROPERTY"),
                   Property.c_str(), NULL);
    if(status != 1 && status != CANNOT_FIND_KEY && status != NO_SUCH_PROPERTY)
      throw VicarException(status, "Call to zldel failed");
    status = zladd(unit(), const_cast<char*>("PROPERTY"),
                   const_cast<char*>(F.c_str()), &Val,
                   const_cast<char*>("PROPERTY"), Property.c_str(),
                   const_cast<char*>("FORMAT"), const_cast<char*>("INT"), NULL);
    if(status != 1)
      throw VicarException(status, "Call to zladd failed");
  }
  note_label_set(F, Property, VICAR_INT);
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Set the value of a label. If the label is already in the file, is
/// is deleted and replaced with this new value. Otherwise, it is
/// simply added. Optionally the label can be part of a Property.
//-----------------------------------------------------------------------

void VicarFile::label_set(const std::string& F, float Val,
                          const std::string& Property)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  // VICAR labels and parameters always use "." (Phase 10 finding 11).
  CLocaleGuard c_locale;
  vicar_name_check(F);
  vicar_property_check(Property);
  int status;
  if(Property.empty()) {
    status = zldel(unit(), const_cast<char*>("SYSTEM"),
                   const_cast<char*>(F.c_str()), NULL);
    if(status != 1 && status != CANNOT_FIND_KEY)
      throw VicarException(status, "Call to zldel failed");
    status = zladd(
        unit(), const_cast<char*>("SYSTEM"), const_cast<char*>(F.c_str()), &Val,
        const_cast<char*>("FORMAT"), const_cast<char*>("REAL"), NULL);
    if(status != 1)
      throw VicarException(status, "Call to zladd failed");
  } else {
    status = zldel(unit(), const_cast<char*>("PROPERTY"),
                   const_cast<char*>(F.c_str()), const_cast<char*>("PROPERTY"),
                   Property.c_str(), NULL);
    if(status != 1 && status != CANNOT_FIND_KEY && status != NO_SUCH_PROPERTY)
      throw VicarException(status, "Call to zldel failed");
    status = zladd(
        unit(), const_cast<char*>("PROPERTY"), const_cast<char*>(F.c_str()),
        &Val, const_cast<char*>("PROPERTY"), Property.c_str(),
        const_cast<char*>("FORMAT"), const_cast<char*>("REAL"), NULL);
    if(status != 1)
      throw VicarException(status, "Call to zladd failed");
  }
  note_label_set(F, Property, VICAR_REAL);
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Set the value of a label. If the label is already in the file, is
/// is deleted and replaced with this new value. Otherwise, it is
/// simply added. Optionally the label can be part of a Property.
//-----------------------------------------------------------------------

void VicarFile::label_set(const std::string& F, double Val,
                          const std::string& Property)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  // VICAR labels and parameters always use "." (Phase 10 finding 11).
  CLocaleGuard c_locale;
  vicar_name_check(F);
  vicar_property_check(Property);
  int status;
  if(Property.empty()) {
    status = zldel(unit(), const_cast<char*>("SYSTEM"),
                   const_cast<char*>(F.c_str()), NULL);
    if(status != 1 && status != CANNOT_FIND_KEY)
      throw VicarException(status, "Call to zldel failed");
    status = zladd(
        unit(), const_cast<char*>("SYSTEM"), const_cast<char*>(F.c_str()), &Val,
        const_cast<char*>("FORMAT"), const_cast<char*>("DOUB"), NULL);
    if(status != 1)
      throw VicarException(status, "Call to zladd failed");
  } else {
    status = zldel(unit(), const_cast<char*>("PROPERTY"),
                   const_cast<char*>(F.c_str()), const_cast<char*>("PROPERTY"),
                   Property.c_str(), NULL);
    if(status != 1 && status != CANNOT_FIND_KEY && status != NO_SUCH_PROPERTY)
      throw VicarException(status, "Call to zldel failed");
    status = zladd(
        unit(), const_cast<char*>("PROPERTY"), const_cast<char*>(F.c_str()),
        &Val, const_cast<char*>("PROPERTY"), Property.c_str(),
        const_cast<char*>("FORMAT"), const_cast<char*>("DOUB"), NULL);
    if(status != 1)
      throw VicarException(status, "Call to zladd failed");
  }
  note_label_set(F, Property, VICAR_REAL);
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Set the value of a label. If the label is already in the file, is
/// is deleted and replaced with this new value. Otherwise, it is
/// simply added. Optionally the label can be part of a Property.
//-----------------------------------------------------------------------

void VicarFile::label_set(const std::string& F, const std::string& Val,
                          const std::string& Property)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  // VICAR labels and parameters always use "." (Phase 10 finding 11).
  CLocaleGuard c_locale;
  vicar_name_check(F);
  vicar_property_check(Property);
  int status;
  if(Property.empty()) {
    status = zldel(unit(), const_cast<char*>("SYSTEM"),
                   const_cast<char*>(F.c_str()), NULL);
    if(status != 1 && status != CANNOT_FIND_KEY)
      throw VicarException(status, "Call to zldel failed");
    status =
        zladd(unit(), const_cast<char*>("SYSTEM"), const_cast<char*>(F.c_str()),
              const_cast<char*>(Val.c_str()), const_cast<char*>("FORMAT"),
              const_cast<char*>("STRING"), NULL);
    if(status != 1)
      throw VicarException(status, "Call to zladd failed");
  } else {
    status = zldel(unit(), const_cast<char*>("PROPERTY"),
                   const_cast<char*>(F.c_str()), const_cast<char*>("PROPERTY"),
                   Property.c_str(), NULL);
    if(status != 1 && status != CANNOT_FIND_KEY && status != NO_SUCH_PROPERTY)
      throw VicarException(status, "Call to zldel failed");
    status =
        zladd(unit(), const_cast<char*>("PROPERTY"),
              const_cast<char*>(F.c_str()), const_cast<char*>(Val.c_str()),
              const_cast<char*>("PROPERTY"), Property.c_str(),
              const_cast<char*>("FORMAT"), const_cast<char*>("STRING"), NULL);
    if(status != 1)
      throw VicarException(status, "Call to zladd failed");
  }
  note_label_set(F, Property, VICAR_STRING, static_cast<int>(Val.size()));
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Read metadata for Rpc.
//-----------------------------------------------------------------------

Rpc VicarFile::rpc() const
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
  if(has_label("NAIF_CODE", g))
    res.naif_code(label<int>("NAIF_CODE", g));
  res.error_bias = parse_double(label<string>("RPC_FIELD2", g).c_str());
  res.error_random = parse_double(label<string>("RPC_FIELD3", g).c_str());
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

// Couple of helper routines for formating rpc labels

// Shortest string that reads back as exactly x. (This used to be
// "%.4f", which lost precision for small scales.)
inline std::string to_s1(double x)
{
  std::array<char, 64> buf{};
  std::to_chars_result r =
      std::to_chars(buf.data(), buf.data() + buf.size(), x);
  return std::string(buf.data(), r.ptr);
}

inline std::string to_s2(double x)
{
  // std::format rather than snprintf, which follows the process's
  // locale (a decimal comma).
  return std::format("{:.16e}", x);
}

//-----------------------------------------------------------------------
/// Set metadata for Rpc.
//-----------------------------------------------------------------------

void VicarFile::rpc(const Rpc& V)
{
  if(V.rpc_type == Rpc::RPC_B)
    label_set("NITF_CETAG", "RPC00B", "GEOTIFF");
  else if(V.rpc_type == Rpc::RPC_A)
    label_set("NITF_CETAG", "RPC00A", "GEOTIFF");
  else
    throw Exception("Unrecognized rpc type");
  int naif_code = CoordinateConverter::EARTH_NAIF_CODE;
  if(V.coordinate_converter)
    naif_code = V.coordinate_converter->naif_code();
  if(naif_code != CoordinateConverter::EARTH_NAIF_CODE)
    label_set("NAIF_CODE", naif_code, "GEOTIFF");
  label_set("RPC_FIELD1", "1", "GEOTIFF");
  label_set("RPC_FIELD2", to_s1(V.error_bias), "GEOTIFF");
  label_set("RPC_FIELD3", to_s1(V.error_random), "GEOTIFF");
  label_set("RPC_FIELD4", to_s1(V.line_offset), "GEOTIFF");
  label_set("RPC_FIELD5", to_s1(V.sample_offset), "GEOTIFF");
  label_set("RPC_FIELD6", to_s1(V.latitude_offset), "GEOTIFF");
  label_set("RPC_FIELD7", to_s1(V.longitude_offset), "GEOTIFF");
  label_set("RPC_FIELD8", to_s1(V.height_offset), "GEOTIFF");
  label_set("RPC_FIELD9", to_s1(V.line_scale), "GEOTIFF");
  label_set("RPC_FIELD10", to_s1(V.sample_scale), "GEOTIFF");
  label_set("RPC_FIELD11", to_s1(V.latitude_scale), "GEOTIFF");
  label_set("RPC_FIELD12", to_s1(V.longitude_scale), "GEOTIFF");
  label_set("RPC_FIELD13", to_s1(V.height_scale), "GEOTIFF");
  for(int i = 1; i <= 20; ++i) {
    std::string is = std::to_string(i);
    label_set("RPC_FIELD14" + is,
              to_s2(V.line_numerator[static_cast<std::size_t>(i - 1)]),
              "GEOTIFF");
    label_set("RPC_FIELD15" + is,
              to_s2(V.line_denominator[static_cast<std::size_t>(i - 1)]),
              "GEOTIFF");
    label_set("RPC_FIELD16" + is,
              to_s2(V.sample_numerator[static_cast<std::size_t>(i - 1)]),
              "GEOTIFF");
    label_set("RPC_FIELD17" + is,
              to_s2(V.sample_denominator[static_cast<std::size_t>(i - 1)]),
              "GEOTIFF");
  }

  // VICAR expects NITF corners when it finds an RPC. We estimate them
  // by finding the corners at the height offset of the RPC. The NITF
  // corners are at the outer corners of the image (image coordinates
  // -0.5 and size - 0.5), as afids writes and reads them, as gdal_rpc
  // writes them and GdalRasterImage::map_info_from_nitf_corner reads
  // them (bug hunt finding 122; until then this wrote the corner pixel
  // centres). GDAL places the GCPs of the same IGEOLO corners at the
  // corner pixel centres, half a pixel inside. See
  // claude_notes/rpc_and_nitf_corner_pixel_convention.md.
  SimpleDem d(V.height_offset);
  const double nl = number_line() - 0.5;
  const double ns = number_sample() - 0.5;
  std::shared_ptr<GroundCoordinate> g1 =
      V.ground_coordinate(ImageCoordinate(-0.5, -0.5), d);
  std::shared_ptr<GroundCoordinate> g2 =
      V.ground_coordinate(ImageCoordinate(-0.5, ns), d);
  std::shared_ptr<GroundCoordinate> g3 =
      V.ground_coordinate(ImageCoordinate(nl, ns), d);
  std::shared_ptr<GroundCoordinate> g4 =
      V.ground_coordinate(ImageCoordinate(nl, -0.5), d);
  label_set("NITF_CORNERLAT1", to_s2(g1->latitude()), "GEOTIFF");
  label_set("NITF_CORNERLON1", to_s2(g1->longitude()), "GEOTIFF");
  label_set("NITF_CORNERLAT2", to_s2(g2->latitude()), "GEOTIFF");
  label_set("NITF_CORNERLON2", to_s2(g2->longitude()), "GEOTIFF");
  label_set("NITF_CORNERLAT3", to_s2(g3->latitude()), "GEOTIFF");
  label_set("NITF_CORNERLON3", to_s2(g3->longitude()), "GEOTIFF");
  label_set("NITF_CORNERLAT4", to_s2(g4->latitude()), "GEOTIFF");
  label_set("NITF_CORNERLON4", to_s2(g4->longitude()), "GEOTIFF");
}

//-----------------------------------------------------------------------
/// Read metadata for Rsm. Note we store this as a separate detached
/// file in either NITF or boost serialization XML format. The VICAR
/// file then has a pointer to the file. The pointer just has a file
/// name, it is assumed the file is in the same directory as the VICAR
/// file.
//-----------------------------------------------------------------------

std::shared_ptr<Rsm> VicarFile::rsm() const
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

std::shared_ptr<ImageGroundConnection> VicarFile::igc_glas_gfm() const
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

//-----------------------------------------------------------------------
/// Set metadata for Rsm. Note we store this as a separate detached
/// file in either NITF or boost serialization XML format. The VICAR
/// file then has a pointer to the file. The pointer just has a file
/// name, it is assumed the file is in the same directory as the VICAR
/// file.
//-----------------------------------------------------------------------

void VicarFile::rsm(const std::shared_ptr<Rsm>& V, rsm_file_type File_type)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
  std::string ext = ".xml";
  if(File_type == RSM_NITF_FILE) {
    ext = ".ntf";
    // Delete the label of the other kind (bug hunt finding 134: the
    // key and property were swapped, so nothing was deleted).
    label_delete("RSM_XML_FILE", "GEOTIFF");
  } else {
    ext = ".xml";
    // Delete the label of the other kind (bug hunt finding 134: the
    // key and property were swapped, so nothing was deleted).
    label_delete("RSM_NITF_FILE", "GEOTIFF");
  }
  std::filesystem::path p(fname_.resolved());
  // Don't think VICAR file will every end with ".xml", but handle this
  // since it is at least possible.
  if(p.extension().string() == ext)
    ext = ext + "2";
  std::filesystem::path dir = p.parent_path();
  std::string fname = p.stem().string() + ext;
  if(File_type == RSM_NITF_FILE) {
    label_set("RSM_NITF_FILE", fname, "GEOTIFF");
    if(V->naif_code() != CoordinateConverter::EARTH_NAIF_CODE)
      label_set("NAIF_CODE", V->naif_code(), "GEOTIFF");
    rsm_write_nitf((dir / fname).string(), V);
  } else {
    label_set("RSM_XML_FILE", fname, "GEOTIFF");
    serialize_write((dir / fname).string(), V);
  }
}

//-----------------------------------------------------------------------
/// Set metadata for GLAS/GFM. Note we store this as a separate detached
/// file in either NITF or boost serialization XML format. The VICAR
/// file then has a pointer to the file. The pointer just has a file
/// name, it is assumed the file is in the same directory as the VICAR
/// file.
//-----------------------------------------------------------------------

void VicarFile::igc_glas_gfm(const std::shared_ptr<ImageGroundConnection>& Igc,
                             glas_gfm_file_type File_type)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
  std::string ext = ".xml";
  if(File_type == GLAS_GFM_NITF_FILE) {
    ext = ".ntf";
    // Delete the label of the other kind (bug hunt finding 134: the
    // key and property were swapped, so nothing was deleted).
    label_delete("GLAS_GFM_XML_FILE", "GEOTIFF");
  } else {
    ext = ".xml";
    // Delete the label of the other kind (bug hunt finding 134: the
    // key and property were swapped, so nothing was deleted).
    label_delete("GLAS_GFM_NITF_FILE", "GEOTIFF");
  }
  std::filesystem::path p(fname_.resolved());
  // Don't think VICAR file will every end with ".xml", but handle this
  // since it is at least possible.
  if(p.extension().string() == ext)
    ext = ext + "2";
  std::filesystem::path dir = p.parent_path();
  // A different name than rsm() uses, so a file can have both.
  std::string fname = p.stem().string() + "_glas_gfm" + ext;
  if(File_type == GLAS_GFM_NITF_FILE) {
    label_set("GLAS_GFM_NITF_FILE", fname, "GEOTIFF");
    if(Igc->naif_code() != CoordinateConverter::EARTH_NAIF_CODE)
      label_set("NAIF_CODE", Igc->naif_code(), "GEOTIFF");
    glas_gfm_write_nitf((dir / fname).string(), Igc);
  } else {
    label_set("GLAS_GFM_XML_FILE", fname, "GEOTIFF");
    serialize_write((dir / fname).string(), Igc);
  }
}

//-----------------------------------------------------------------------
/// Close and reopen the file. Vicar is odd about reading to the end
/// of the file, and we sometimes need to reopen it to clear end of
/// file status.
//-----------------------------------------------------------------------

void VicarFile::reopen_file() const
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  if(unit() == -1)
    throw Exception("VICAR file " + fname_.description() + " is closed");
  int u = unit();
  int status = zvclose(u, NULL);
  if(status != 1 && status != FILE_NOT_OPEN) {
    // The file counts as closed: calling zvclose again on the unit (the
    // destructor's close, say) crashes the VICAR library (finding 83).
    unit_ = -1;
    throw VicarException(status, "Call to zvclose failed for unit " +
                                     std::to_string(u) + " file name " +
                                     file_name());
  }
  // Use UPDATE access for both WRITE and UPDATE, since you can't
  // reopen a file for WRITE.
  std::string a = (access_ == READ ? "READ" : "UPDATE");
  status = zvopen(unit(), "OP", a.c_str(), NULL);
  if(status != 1)
    throw VicarException(status, "Call to zvopen failed for file " +
                                     fname_.description());
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// This is a thin wrapper around the RTL function zvread. If the
/// VICAR library is installed then we just forward to that library,
/// otherwise we throw an exception saying that it isn't available.
//-----------------------------------------------------------------------

int VicarFile::zvreadw(void* buffer, int Line, int Band) const
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  int status =
      zvread(unit(), buffer, "LINE", Line, "BAND", Band, "NBANDS", 1, NULL);

  // Vicar is odd about reading to the end of file. If we get this
  // error, then try closing and reopening file and then doing the read.

  if(status == END_OF_FILE) {
    reopen_file();
    status =
        zvread(unit(), buffer, "LINE", Line, "BAND", Band, "NBANDS", 1, NULL);
  }
  return status;
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// This is a thin wrapper around the RTL function zvread. If the
/// VICAR library is installed then we just forward to that library,
/// otherwise we throw an exception saying that it isn't available.
//-----------------------------------------------------------------------

int VicarFile::zvreadw(void* buffer, int Band) const
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  int status = zvread(unit(), buffer, "BAND", Band, "NBANDS", 1, NULL);

  // Vicar is odd about reading to the end of file. If we get this
  // error, then try closing and reopening file and then doing the read.

  if(status == END_OF_FILE) {
    reopen_file();
    status = zvread(unit(), buffer, "BAND", Band, "NBANDS", 1, NULL);
  }
  return status;
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// This is a thin wrapper around the RTL function zvwrit. If the
/// VICAR library is installed then we just forward to that library,
/// otherwise we throw an exception saying that it isn't available.
//-----------------------------------------------------------------------

int VicarFile::zvwritw(void* buffer, int Band)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  return zvwrit(unit(), buffer, "BAND", Band, "NBANDS", 1, NULL);
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// This is a thin wrapper around the RTL function zvwrit. If the
/// VICAR library is installed then we just forward to that library,
/// otherwise we throw an exception saying that it isn't available.
//-----------------------------------------------------------------------

int VicarFile::zvwritw(void* buffer, int Line, int Band)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  return zvwrit(unit(), buffer, "LINE", Line, "BAND", Band, NULL);
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// This is a thin wrapper around the RTL function zlget. If the
/// VICAR library is installed then we just forward to that library,
/// otherwise we throw an exception saying that it isn't available.
//-----------------------------------------------------------------------

int VicarFile::zlgetw(int unit, const char* type, const char* key, char* value)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  // VICAR labels and parameters always use "." (Phase 10 finding 11).
  CLocaleGuard c_locale;
  vicar_name_check(key);
  return zlget(unit, const_cast<char*>(type), const_cast<char*>(key), value,
               NULL);
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// This is a thin wrapper around the RTL function zlget. If the
/// VICAR library is installed then we just forward to that library,
/// otherwise we throw an exception saying that it isn't available.
//-----------------------------------------------------------------------

int VicarFile::zlgetsh(int unit, const char* key, char* value)
{
#ifdef HAVE_VICAR_RTL
  int status = VicarFile::zlgetw(unit, "SYSTEM", const_cast<char*>(key), value);
  if(status == CANNOT_FIND_KEY)
    status = VicarFile::zlgetw(unit, "HISTORY", const_cast<char*>(key), value);
  return status;
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// This is a thin wrapper around the RTL function zlget. If the
/// VICAR library is installed then we just forward to that library,
/// otherwise we throw an exception saying that it isn't available.
//-----------------------------------------------------------------------

int VicarFile::zlgetsh(int unit, const char* key, char* value, int ulen)
{
#ifdef HAVE_VICAR_RTL
  int status =
      VicarFile::zlgetw(unit, "SYSTEM", const_cast<char*>(key), value, ulen);
  if(status == CANNOT_FIND_KEY)
    status =
        VicarFile::zlgetw(unit, "HISTORY", const_cast<char*>(key), value, ulen);
  return status;
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// This is a thin wrapper around the RTL function zlget. If the
/// VICAR library is installed then we just forward to that library,
/// otherwise we throw an exception saying that it isn't available.
//-----------------------------------------------------------------------

int VicarFile::zlgetw(int unit, const char* type, const char* key, char* value,
                      const char* prop)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  // VICAR labels and parameters always use "." (Phase 10 finding 11).
  CLocaleGuard c_locale;
  vicar_name_check(key);
  if(prop)
    vicar_property_check(prop);
  return zlget(unit, const_cast<char*>(type), const_cast<char*>(key), value,
               "PROPERTY", prop, NULL);
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// This is a thin wrapper around the RTL function zlget. If the
/// VICAR library is installed then we just forward to that library,
/// otherwise we throw an exception saying that it isn't available.
//-----------------------------------------------------------------------

int VicarFile::zlgetw(int unit, const char* type, const char* key, char* value,
                      int ulen)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  // VICAR labels and parameters always use "." (Phase 10 finding 11).
  CLocaleGuard c_locale;
  vicar_name_check(key);
  return zlget(unit, const_cast<char*>(type), const_cast<char*>(key), value,
               "ULEN", ulen, NULL);
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// This is a thin wrapper around the RTL function zlget. If the
/// VICAR library is installed then we just forward to that library,
/// otherwise we throw an exception saying that it isn't available.
//-----------------------------------------------------------------------

//-----------------------------------------------------------------------
/// Read a REAL label converted to double (VICAR reports double labels
/// as REAL; reading them as float would lose precision). Prop can be
/// null for a SYSTEM (or HISTORY) label.
//-----------------------------------------------------------------------

int VicarFile::zlget_double(int unit, const char* key, double* value,
                            const char* prop)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  // VICAR labels and parameters always use "." (Phase 10 finding 11).
  CLocaleGuard c_locale;
  vicar_name_check(key);
  if(prop)
    vicar_property_check(prop);
  if(prop)
    return zlget(unit, const_cast<char*>("PROPERTY"), const_cast<char*>(key),
                 reinterpret_cast<char*>(value), "FORMAT", "DOUB", "PROPERTY",
                 prop, NULL);
  int status = zlget(unit, const_cast<char*>("SYSTEM"), const_cast<char*>(key),
                     reinterpret_cast<char*>(value), "FORMAT", "DOUB", NULL);
  if(status == CANNOT_FIND_KEY)
    status = zlget(unit, const_cast<char*>("HISTORY"), const_cast<char*>(key),
                   reinterpret_cast<char*>(value), "FORMAT", "DOUB", NULL);
  return status;
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Keep the label list up to date when we add a label (it is otherwise
/// only read when the file is opened).
//-----------------------------------------------------------------------

void VicarFile::note_label_set(const std::string& F,
                               const std::string& Property, int Type,
                               int Maxlength)
{
  std::string k = (Property.empty() ? F : Property + " " + F);
  label_type_[k] = Type;
  label_nelement_[k] = 1;
  if(Type == VICAR_STRING)
    label_maxlength_[k] = Maxlength;
  else
    label_maxlength_.erase(k);
  if(!Property.empty())
    prop_set_.insert(Property);
  // The map is read from the GEOTIFF labels: read it again next time
  // (finding 181)
  if(Property == "GEOTIFF")
    map_info_.reset();
}

void VicarFile::note_label_delete(const std::string& F,
                                  const std::string& Property)
{
  std::string k = (Property.empty() ? F : Property + " " + F);
  label_type_.erase(k);
  label_nelement_.erase(k);
  label_maxlength_.erase(k);
  if(Property == "GEOTIFF")
    map_info_.reset();
}

int VicarFile::zlgetw(int unit, const char* type, const char* key, char* value,
                      int ulen, const char* prop)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  // VICAR labels and parameters always use "." (Phase 10 finding 11).
  CLocaleGuard c_locale;
  vicar_name_check(key);
  if(prop)
    vicar_property_check(prop);
  return zlget(unit, const_cast<char*>(type), const_cast<char*>(key), value,
               "ULEN", ulen, "PROPERTY", prop, NULL);
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// This is a thin wrapper around the RTL function zvzinit. If the
/// VICAR library is installed then we just forward to that library,
/// otherwise we throw an exception saying that it isn't available.
//-----------------------------------------------------------------------

int VicarFile::zvzinitw(int argc, char** argv)
{
  const std::scoped_lock rtl_lock(serial_io_mutex());
#ifdef HAVE_VICAR_RTL
  return zvzinit(argc, argv);
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Return true if vicar functionality is available, otherwise return
/// false. We have vicar functionality of the library was configured
/// to use the VICAR library.
//-----------------------------------------------------------------------

bool VicarFile::vicar_available()
{
#ifdef HAVE_VICAR_RTL
  return true;
#else
  return false;
#endif
}
