#pragma once
#include "geocal_exception.h"
#include "archive_path.h"
#include "image_ground_connection.h"
#include "map_info.h"
#include "geocal_rpc.h"
#include "rsm.h"
#include <boost/utility.hpp>
#include <atomic>
#include <map>
#include <set>
#include <vector>
#include <string>

namespace GeoCal {
//********************************************************************
// Note that when you port to a different machine, these types may
// need to be changed.
//********************************************************************
using VicarByte = unsigned char;
using VicarHalf = short int;
using VicarFull = int;
using VicarFloat = float;
using VicarDouble = double;
namespace VicarType {
template<class T> std::string vicar_type();
template<> inline std::string vicar_type<VicarByte>()
{
  return "BYTE";
}
template<> inline std::string vicar_type<VicarHalf>()
{
  return "HALF";
}
template<> inline std::string vicar_type<VicarFull>()
{
  return "FULL";
}
template<> inline std::string vicar_type<VicarFloat>()
{
  return "REAL";
}
template<> inline std::string vicar_type<VicarDouble>()
{
  return "DOUB";
}
}

/****************************************************************/ /**
  This handles opening and closing a Vicar file. This class doesn't
  actually read and write data, but is used by other classes which do.

  This uses the VICAR RTL, which is documented at 
  http://www-mipl.jpl.nasa.gov/RTL

  If the VICAR RTL library wasn't available when this geocal was
  built, then this class will just throw an exception when we try to
  do anything with a VICAR file.

  As an implementation detail, the class VicarFile and IbisFile need
  to coordinate in translating file names to unit numbers since the
  same underlying Vicar routine zvunit is used by both. We arbitrarily
  have VicarFile handle this, and IbisFile accesses VicarFile when it
  needs to do this.

  Also a note for developers. The Vicar RTL library uses various
  variable argument functions. You need to end the list of arguments
  with "NULL". Note that a cast to a point type is *mandatory*, you
  can't just say "0". If say "0" then you will get fairly difficult to
  track down errors. Without the cast, this gets passed as an int,
  which the RTL library code will then try to interpret as a char *.
  va_args has undefined behavior when called with the wrong type,
  ranging from seeming to work to core dumping.

  Because of the complication involved, we have separated out the
  functionality of reading and writing MapInfo metadata. This is done
  by the class VicarOgr. This is handled behind the scenes, so for a
  user of this class this separation makes no difference. But if you
  are looking for the code that does this, you'll need to look in
  VicarOgr.

  The current implementation of the MapInfo metadata requires the GDAL
  library to be available. If this isn't you can still build the
  GeoCal system but any attempt to read or write MapInfo metadata will
  trigger an exception.

  Thread safety: not thread safe: the const functions cache the size
  and MapInfo in mutable members without a lock, so use one VicarFile
  from one thread at a time. The VICAR RTL isn't thread safe either:
  every function here that calls it holds serial_io_mutex(), the lock a
  RasterMultifile holds around its own RTL opens and reads, so a
  VicarFile used in one thread doesn't collide with a parallel call
  reading a multifile's VICAR files (or with another VicarFile in
  another thread). The VICAR GDAL plugin (1.14 on) has a lock of its
  own; the two don't know about each other.
*******************************************************************/

class VicarFile : public Printable<VicarFile> {
public:
  //-----------------------------------------------------------------------
  /// Type of each label found in the file
  //-----------------------------------------------------------------------
  enum label_type { VICAR_INT, VICAR_REAL, VICAR_STRING };

  //-----------------------------------------------------------------------
  /// Type of data in file.
  //-----------------------------------------------------------------------

  enum data_type {
    VICAR_BYTE,
    VICAR_HALF,
    VICAR_FULL,
    VICAR_FLOAT,
    VICAR_DOUBLE
  };

  //-----------------------------------------------------------------------
  /// Type of access.
  //-----------------------------------------------------------------------

  enum access_type { READ, WRITE, UPDATE };
  // int: any int value is a valid compression (the reader checks it)
  enum compression : int { NONE, BASIC, BASIC2 };

  //-----------------------------------------------------------------------
  /// Type of RSM file we generate if we are writing it.
  //-----------------------------------------------------------------------

  enum rsm_file_type { RSM_XML_FILE, RSM_NITF_FILE };

  //-----------------------------------------------------------------------
  /// Type of GLAS/GFM file we generate if we are writing it.
  //-----------------------------------------------------------------------

  enum glas_gfm_file_type { GLAS_GFM_XML_FILE, GLAS_GFM_NITF_FILE };

  explicit VicarFile(const std::string& Fname, access_type Access = READ,
                     bool Force_area_pixel = false);
  VicarFile(const std::string& Fname, int Number_line, int Number_sample,
            const std::string& Type = "BYTE", compression C = NONE);
  VicarFile(const std::string& Fname, int Number_line, int Number_sample,
            int Number_band, const std::string& Type = "BYTE",
            const std::string& Org = "BSQ", compression C = NONE);
  explicit VicarFile(int Instance, access_type Access = READ,
                     const std::string& Name = "INP");
  VicarFile(int Instance, int Number_line, int Number_sample,
            int Number_band = 1, const std::string& Type = "BYTE",
            const std::string& Name = "OUT", const std::string& Org = "BSQ",
            compression C = NONE);
  VicarFile(const VicarFile&) = delete;
  VicarFile& operator=(const VicarFile&) = delete;
  ~VicarFile() override;

  //-----------------------------------------------------------------------
  /// Access type of file.
  //-----------------------------------------------------------------------

  access_type access() const { return access_; }

  //-----------------------------------------------------------------------
  /// If true, then force the file to be treated as "pixel is area".
  /// This is really just meant as a work around for the SRTM data,
  /// which incorrectly labels the data as "point" rather than
  /// "area". Since this is a 15 meter difference, it matters for many
  /// applications. Most users should just ignore this value.
  //-----------------------------------------------------------------------

  bool force_area_pixel() const { return force_area_pixel_; }

  //-----------------------------------------------------------------------
  /// File name, as given (to the constructor, or in the archive this was
  /// read from), so it may be relative.
  //-----------------------------------------------------------------------

  const std::string& file_name() const { return fname_.written(); }

  //-----------------------------------------------------------------------
  /// The absolute path of the file we opened (see ArchivePath).
  //-----------------------------------------------------------------------

  const std::string& resolved_file_name() const { return fname_.resolved(); }

  //-----------------------------------------------------------------------
  /// The file name as written and resolved, e.g. for a class that saves
  /// it (ArchivePath::save_name).
  //-----------------------------------------------------------------------

  const ArchivePath& archive_path() const { return fname_; }

  static bool is_vicar_file(const std::string& Fname);

  //-----------------------------------------------------------------------
  /// Map between Label names and the type of the label.
  /// As a convention, we store a label that is part of a property as
  /// the string "property label". We can break this out in the future
  /// if needed, but for now this seems sufficient.
  //-----------------------------------------------------------------------

  const std::map<std::string, int>& label_type() const { return label_type_; }

  //-----------------------------------------------------------------------
  /// Test if a label is found in a file, and if so return
  /// true. Otherwise return false.
  //-----------------------------------------------------------------------
  bool has_label(const std::string& Lbl, const std::string& Property = "") const
  {
    std::string t = (Property.empty() ? Lbl : Property + " " + Lbl);
    return label_type_.contains(t);
  }

  //-----------------------------------------------------------------------
  /// Map between Label names and the number of elements.
  /// As a convention, we store a label that is part of a property as
  /// the string "property label". We can break this out in the future
  /// if needed, but for now this seems sufficient.
  //-----------------------------------------------------------------------

  const std::map<std::string, int>& label_nelement() const
  {
    return label_nelement_;
  }

  //-----------------------------------------------------------------------
  /// List of properties.
  //-----------------------------------------------------------------------

  const std::set<std::string>& property() const { return prop_set_; }

  //-----------------------------------------------------------------------
  /// Return value for the given label. Optionally also supply a
  /// property for labels that are part of one (e.g., GEOTIFF)
  //-----------------------------------------------------------------------

  template<class T>
  T label(const std::string& F, const std::string& Property = "") const;

  //-----------------------------------------------------------------------
  /// Non template form of label, useful in some contexts.
  //-----------------------------------------------------------------------

  inline std::string label_string(const std::string& F,
                                  const std::string& Property = "") const;

  void label_delete(const std::string& F, const std::string& Property = "");
  void label_set(const std::string& F, int Val,
                 const std::string& Property = "");
  void label_set(const std::string& F, float Val,
                 const std::string& Property = "");
  void label_set(const std::string& F, double Val,
                 const std::string& Property = "");
  void label_set(const std::string& F, const std::string& Val,
                 const std::string& Property = "");

  //-----------------------------------------------------------------------
  /// Number of lines in file.
  //-----------------------------------------------------------------------

  int number_line() const { return number_line_; }

  //-----------------------------------------------------------------------
  /// Number of bands in file.
  //-----------------------------------------------------------------------

  int number_band() const { return number_band_; }

  //-----------------------------------------------------------------------
  /// Number of samples in file.
  //-----------------------------------------------------------------------

  int number_sample() const { return number_sample_; }

  //-----------------------------------------------------------------------
  /// Close file
  //-----------------------------------------------------------------------

  void close();

  //-----------------------------------------------------------------------
  /// Flush data to disk.
  //-----------------------------------------------------------------------

  void flush() const { reopen_file(); }
  void reopen_file() const;

  //-----------------------------------------------------------------------
  /// Type of data in file
  //-----------------------------------------------------------------------

  data_type type() const { return type_; }

  //-----------------------------------------------------------------------
  /// Unit number for VicarFile
  //-----------------------------------------------------------------------

  int unit() const { return unit_; }

  bool has_map_info() const;
  bool has_rpc() const;
  bool has_rsm() const;
  bool has_igc_glas_gfm() const;
  MapInfo map_info() const;
  void map_info(const MapInfo& M);
  Rpc rpc() const;
  void rpc(const Rpc& V);
  std::shared_ptr<Rsm> rsm() const;
  void rsm(const std::shared_ptr<Rsm>& V,
           rsm_file_type File_type = RSM_NITF_FILE);
  std::shared_ptr<ImageGroundConnection> igc_glas_gfm() const;
  void igc_glas_gfm(const std::shared_ptr<ImageGroundConnection>& Igc,
                    glas_gfm_file_type File_type = GLAS_GFM_NITF_FILE);

  static int file_name_to_unit(const std::string& Fname);

  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------

  virtual void print(std::ostream& Os) const
  {
    Os << "Vicar File \n"
       << "  File:          " << file_name() << "\n"
       << "  Number line:   " << number_line() << "\n"
       << "  Number sample: " << number_sample() << "\n";
  }

  int zvreadw(void* buffer, int Line, int Band) const;
  int zvreadw(void* buffer, int Band) const;
  int zvwritw(void* buffer, int Band);
  int zvwritw(void* buffer, int Line, int Band);
  static int zlgetw(int unit, const char* type, const char* key, char* value);
  static int zlgetsh(int unit, const char* key, char* value);
  static int zlgetsh(int unit, const char* key, char* value, int ulen);
  static int zlgetw(int unit, const char* type, const char* key, char* value,
                    const char* prop);
  static int zlgetw(int unit, const char* type, const char* key, char* value,
                    int ulen);
  static int zlgetw(int unit, const char* type, const char* key, char* value,
                    int ulen, const char* prop);
  static int zlget_double(int unit, const char* key, double* value,
                          const char* prop);
  static int zvzinitw(int argc, char** argv);

  static bool vicar_available();
protected:
  VicarFile() = default;
private:
  mutable std::shared_ptr<MapInfo> map_info_;
  ///< Cache of MapInfo information.
  std::set<std::string> prop_set_; ///<List of properties.
  ArchivePath fname_;
  bool force_area_pixel_{};
  mutable int unit_{}; ///< -1 once closed (reopen_file can close it)
  mutable int number_line_{};
  mutable int number_sample_{};
  mutable int number_band_{};
  access_type access_ = READ;
  data_type type_ = VICAR_BYTE;
  std::map<std::string, int> label_type_;
  std::map<std::string, int> label_nelement_;
  std::map<std::string, int> label_maxlength_;
  ///< Maximum length of a string. We
  /// only have entries here for labels
  /// that are type string.

  /// Instance number, which must be unique for each file. Atomic, but
  /// the VICAR RTL itself is used from one thread at a time.
  static std::atomic<int> instance;
  void open_unit();
  void set_type(const std::string& Type);
  void note_label_set(const std::string& F, const std::string& Property,
                      int Type, int Maxlength = 0);
  void note_label_delete(const std::string& F, const std::string& Property);
  GEOCAL_SERIALIZABLE_WITH_SPLIT();
};

//-----------------------------------------------------------------------
/// Return value for the given label.
//-----------------------------------------------------------------------

template<>
inline int VicarFile::label<int>(const std::string& F,
                                 const std::string& Property) const
{
  std::string t = F;
  if(!Property.empty())
    t = Property + " " + t;
  if(label_type().count(t) != 1)
    throw Exception("Label " + F + " is not found in file " +
                    fname_.description());
  if((*label_type().find(t)).second != VICAR_INT)
    throw Exception("Label " + F + " is not int type in file " +
                    fname_.description());
  if((*label_nelement().find(t)).second != 1)
    throw Exception("Label " + F + " is not a single value in file " +
                    fname_.description());
  int res;
  int status;
  if(!Property.empty()) {
    status = VicarFile::zlgetw(unit(), "PROPERTY", F.c_str(),
                               reinterpret_cast<char*>(&res), Property.c_str());
  } else {
    status =
        VicarFile::zlgetsh(unit(), F.c_str(), reinterpret_cast<char*>(&res));
  }
  if(status != 1)
    throw VicarException(status, "zlget failed for label " + F + " of file " +
                                     fname_.description());
  return res;
}

//-----------------------------------------------------------------------
/// Return value for the given label.
//-----------------------------------------------------------------------

template<>
inline std::vector<int>
VicarFile::label<std::vector<int>>(const std::string& F,
                                   const std::string& Property) const
{
  std::string t = F;
  if(!Property.empty())
    t = Property + " " + t;
  if(label_type().count(t) != 1)
    throw Exception("Label " + F + " is not found in file " +
                    fname_.description());
  if((*label_type().find(t)).second != VICAR_INT)
    throw Exception("Label " + F + " is not int type in file " +
                    fname_.description());
  std::vector<int> res(
      static_cast<std::size_t>((*label_nelement().find(t)).second));
  int status;
  if(!Property.empty()) {
    status = VicarFile::zlgetw(unit(), "PROPERTY", F.c_str(),
                               reinterpret_cast<char*>(res.data()),
                               Property.c_str());
  } else {
    status = VicarFile::zlgetsh(unit(), F.c_str(),
                                reinterpret_cast<char*>(res.data()));
  }
  if(status != 1)
    throw VicarException(status, "zlget failed for label " + F + " of file " +
                                     fname_.description());
  return res;
}

//-----------------------------------------------------------------------
/// Return value for the given label.
//-----------------------------------------------------------------------

template<>
inline float VicarFile::label<float>(const std::string& F,
                                     const std::string& Property) const
{
  std::string t = F;
  if(!Property.empty())
    t = Property + " " + t;
  if(label_type().count(t) != 1)
    throw Exception("Label " + F + " is not found in file " +
                    fname_.description());
  if((*label_type().find(t)).second != VICAR_REAL)
    throw Exception("Label " + F + " is not real type in file " +
                    fname_.description());
  if((*label_nelement().find(t)).second != 1)
    throw Exception("Label " + F + " is not a single value in file " +
                    fname_.description());
  float res;
  int status;
  if(!Property.empty()) {
    status = VicarFile::zlgetw(unit(), "PROPERTY", F.c_str(),
                               reinterpret_cast<char*>(&res), Property.c_str());
  } else {
    status =
        VicarFile::zlgetsh(unit(), F.c_str(), reinterpret_cast<char*>(&res));
  }
  if(status != 1)
    throw VicarException(status, "zlget failed for label " + F + " of file " +
                                     fname_.description());
  return res;
}

//-----------------------------------------------------------------------
/// Return value for the given label.
//-----------------------------------------------------------------------

template<>
inline std::vector<float>
VicarFile::label<std::vector<float>>(const std::string& F,
                                     const std::string& Property) const
{
  std::string t = F;
  if(!Property.empty())
    t = Property + " " + t;
  if(label_type().count(t) != 1)
    throw Exception("Label " + F + " is not found in file " +
                    fname_.description());
  if((*label_type().find(t)).second != VICAR_REAL)
    throw Exception("Label " + F + " is not real type in file " +
                    fname_.description());
  std::vector<float> res(
      static_cast<std::size_t>((*label_nelement().find(t)).second));
  int status;
  if(!Property.empty()) {
    status = VicarFile::zlgetw(unit(), "PROPERTY", F.c_str(),
                               reinterpret_cast<char*>(res.data()),
                               Property.c_str());
  } else {
    status = VicarFile::zlgetsh(unit(), F.c_str(),
                                reinterpret_cast<char*>(res.data()));
  }
  if(status != 1)
    throw VicarException(status, "zlget failed for label " + F + " of file " +
                                     fname_.description());
  return res;
}

//-----------------------------------------------------------------------
/// Return value for the given label.
//-----------------------------------------------------------------------

template<>
inline double VicarFile::label<double>(const std::string& F,
                                       const std::string& Property) const
{
  std::string t = F;
  if(!Property.empty())
    t = Property + " " + t;
  if(label_type().count(t) != 1)
    throw Exception("Label " + F + " is not found in file " +
                    fname_.description());
  // VICAR reports double labels as REAL. We read REAL labels (float or
  // double) converted to double, so double labels keep their precision.
  if((*label_type().find(t)).second != VICAR_REAL)
    throw Exception("Label " + F + " is not real type in file " +
                    fname_.description());
  if((*label_nelement().find(t)).second != 1)
    throw Exception("Label " + F + " is not a single value in file " +
                    fname_.description());
  double res;
  int status;
  status =
      VicarFile::zlget_double(unit(), F.c_str(), &res,
                              (!Property.empty() ? Property.c_str() : nullptr));
  if(status != 1)
    throw VicarException(status, "zlget failed for label " + F + " of file " +
                                     fname_.description());
  return res;
}

//-----------------------------------------------------------------------
/// Return value for the given label.
//-----------------------------------------------------------------------

template<>
inline std::vector<double>
VicarFile::label<std::vector<double>>(const std::string& F,
                                      const std::string& Property) const
{
  std::string t = F;
  if(!Property.empty())
    t = Property + " " + t;
  if(label_type().count(t) != 1)
    throw Exception("Label " + F + " is not found in file " +
                    fname_.description());
  // VICAR reports double labels as REAL. We read REAL labels (float or
  // double) converted to double, so double labels keep their precision.
  if((*label_type().find(t)).second != VICAR_REAL)
    throw Exception("Label " + F + " is not real type in file " +
                    fname_.description());
  std::vector<double> res(
      static_cast<std::size_t>((*label_nelement().find(t)).second));
  int status;
  status =
      VicarFile::zlget_double(unit(), F.c_str(), res.data(),
                              (!Property.empty() ? Property.c_str() : nullptr));
  if(status != 1)
    throw VicarException(status, "zlget failed for label " + F + " of file " +
                                     fname_.description());
  return res;
}

//-----------------------------------------------------------------------
/// Return value for the given label.
//-----------------------------------------------------------------------

template<>
inline std::string
VicarFile::label<std::string>(const std::string& F,
                              const std::string& Property) const
{
  std::string t = F;
  if(!Property.empty())
    t = Property + " " + t;
  if(label_type().count(t) != 1)
    throw Exception("Label " + F + " is not found in file " +
                    fname_.description());
  if((*label_type().find(t)).second != VICAR_STRING)
    throw Exception("Label " + F + " is not string type in file " +
                    fname_.description());
  if((*label_nelement().find(t)).second != 1)
    throw Exception("Label " + F + " is not a single value in file " +
                    fname_.description());
  std::vector<char> buf(
      static_cast<std::size_t>((*label_maxlength_.find(t)).second + 1));
  int status;
  if(!Property.empty()) {
    status = VicarFile::zlgetw(unit(), "PROPERTY", F.c_str(),
                               reinterpret_cast<char*>(buf.data()),
                               Property.c_str());
  } else {
    status = VicarFile::zlgetsh(unit(), F.c_str(),
                                reinterpret_cast<char*>(buf.data()));
  }
  if(status != 1)
    throw VicarException(status, "zlget failed for label " + F + " of file " +
                                     fname_.description());
  return std::string(buf.data());
}

template<>
inline std::vector<std::string>
VicarFile::label<std::vector<std::string>>(const std::string& F,
                                           const std::string& Property) const
{
  std::string t = F;
  if(!Property.empty())
    t = Property + " " + t;
  if(label_type().count(t) != 1)
    throw Exception("Label " + F + " is not found in file " +
                    fname_.description());
  if((*label_type().find(t)).second != VICAR_STRING)
    throw Exception("Label " + F + " is not string type in file " +
                    fname_.description());
  int nelem = (*label_nelement().find(t)).second;
  int ulen = (*label_maxlength_.find(t)).second + 1;
  std::vector<char> buf(static_cast<size_t>(nelem) *
                        static_cast<std::size_t>(ulen));
  int status;
  if(!Property.empty()) {
    status = VicarFile::zlgetw(unit(), "PROPERTY", F.c_str(),
                               reinterpret_cast<char*>(buf.data()), ulen,
                               Property.c_str());
  } else {
    status = VicarFile::zlgetsh(unit(), F.c_str(),
                                reinterpret_cast<char*>(buf.data()), ulen);
  }
  if(status != 1)
    throw VicarException(status, "zlget failed for label " + F + " of file " +
                                     fname_.description());
  std::vector<std::string> res(static_cast<std::size_t>(nelem));
  for(int i = 0; i < nelem; ++i)
    res[static_cast<std::size_t>(i)] = std::string(
        &(buf[static_cast<size_t>(i) * static_cast<std::size_t>(ulen)]));
  return res;
}

inline std::string VicarFile::label_string(const std::string& F,
                                           const std::string& Property) const
{
  return label<std::string>(F, Property);
}
}

GEOCAL_EXPORT_KEY(VicarFile);
