#pragma once
#include "printable.h"
#include "archive_path.h"
#include <boost/utility.hpp>
#include <unistd.h>
#include <stdint.h>
#include <vector>
#include <blitz/array.h>
#include <utility>

struct TIFF;
struct GTIF;

namespace GeoCal {
/****************************************************************/ /**
  Provide direct access to a GeoTiff file. Note that this is a
  pretty low level class, you almost certainly don't want to be
  using this but instead want something like a GdalRasterImage. But
  this class if useful if you need to do low level things with a
  geotiff file like directly read and write geotiff tags.

  A note on the hardcode values/protypes:

  Normally we wouldn't have prototypes and hard coded values defined
  directly in a class. However, we have a special case. We know that
  GDAL will supply the GeoTIFF library, because if it isn't found on
  the system GDAL will use its own private copy. However, we don't
  know that the GeoTIFF headers will be available. GDAL doesn't
  install them, and unless there is a another copy of GeoTIFF
  available they won't be found. Since it is entirely possible to have
  GDAL installed but GeoTIFF not, we don't want to add a dependency on
  this library that we don't really need. So, we define the prototypes
  here. There is a risk that these prototypes will become out of date,
  in which case we'll need to update these. But the GeoTIFF library
  hasn't changed in some time, so the trade against adding a
  dependency is probably a good one.

  An update - the newer version of gdal doesn't have the same symbols
  exposed. So we can't depend on gdal. We have a direct dependency
  on geotiff. We can remove the hardcoded stuff at some point, but
  for now just leave in place since we already have that.

  Thread safety: not thread safe (one libtiff handle). Use from one
  thread only.
*******************************************************************/

class GeotiffFile : public Printable<GeotiffFile> {
public:
  using geocode_t = unsigned short;
  // Note that all of these hard coded values are actually registered in
  // the GeoTIFF standard. This should mean that they are fairly stable
  // and unlikely to change.
  // Fixed underlying type, so any key number (e.g. one this list doesn't
  // have) is a valid value.
  using geokey_t = enum : int {
    GTModelTypeGeoKey = 1024,
    GTRasterTypeGeoKey = 1025,
    GTCitationGeoKey = 1026,
    GeographicTypeGeoKey = 2048,
    GeogCitationGeoKey = 2049,
    GeogGeodeticDatumGeoKey = 2050,
    GeogPrimeMeridianGeoKey = 2051,
    GeogLinearUnitsGeoKey = 2052,
    GeogLinearUnitSizeGeoKey = 2053,
    GeogAngularUnitsGeoKey = 2054,
    GeogAngularUnitSizeGeoKey = 2055,
    GeogEllipsoidGeoKey = 2056,
    GeogSemiMajorAxisGeoKey = 2057,
    GeogSemiMinorAxisGeoKey = 2058,
    GeogInvFlatteningGeoKey = 2059,
    GeogAzimuthUnitsGeoKey = 2060,
    GeogPrimeMeridianLongGeoKey = 2061,
    ProjectedCSTypeGeoKey = 3072,
    PCSCitationGeoKey = 3073,
    ProjectionGeoKey = 3074,
    ProjCoordTransGeoKey = 3075,
    ProjLinearUnitsGeoKey = 3076,
    ProjLinearUnitSizeGeoKey = 3077,
    ProjStdParallel1GeoKey = 3078,
    ProjStdParallelGeoKey = ProjStdParallel1GeoKey,
    ProjStdParallel2GeoKey = 3079,
    ProjNatOriginLongGeoKey = 3080,
    ProjOriginLongGeoKey = ProjNatOriginLongGeoKey,
    ProjNatOriginLatGeoKey = 3081,
    ProjOriginLatGeoKey = ProjNatOriginLatGeoKey,
    ProjFalseEastingGeoKey = 3082,
    ProjFalseNorthingGeoKey = 3083,
    ProjFalseOriginLongGeoKey = 3084,
    ProjFalseOriginLatGeoKey = 3085,
    ProjFalseOriginEastingGeoKey = 3086,
    ProjFalseOriginNorthingGeoKey = 3087,
    ProjCenterLongGeoKey = 3088,
    ProjCenterLatGeoKey = 3089,
    ProjCenterEastingGeoKey = 3090,
    ProjCenterNorthingGeoKey = 3091,
    ProjScaleAtNatOriginGeoKey = 3092,
    ProjScaleAtOriginGeoKey = ProjScaleAtNatOriginGeoKey,
    ProjScaleAtCenterGeoKey = 3093,
    ProjAzimuthAngleGeoKey = 3094,
    ProjStraightVertPoleLongGeoKey = 3095,
    ProjRectifiedGridAngleGeoKey = 3096,
    VerticalCSTypeGeoKey = 4096,
    VerticalCitationGeoKey = 4097,
    VerticalDatumGeoKey = 4098,
    VerticalUnitsGeoKey = 4099
  };
  using tagtype_t = enum {
    TYPE_BYTE = 1,
    TYPE_SHORT = 2,
    TYPE_LONG = 3,
    TYPE_RATIONAL = 4,
    TYPE_ASCII = 5,
    TYPE_FLOAT = 6,
    TYPE_DOUBLE = 7,
    TYPE_SBYTE = 8,
    TYPE_SSHORT = 9,
    TYPE_SLONG = 10,
    TYPE_UNKNOWN = 11
  };
  using tiftag_t = enum {
    TIFFTAG_GEOPIXELSCALE = 33550,
    TIFFTAG_GEOTIEPOINTS = 33922,
    TIFFTAG_GEOTRANSMATRIX = 34264,
    TIFFTAG_IMAGEWIDTH = 256,
    TIFFTAG_IMAGELENGTH = 257,
    TIFFTAG_COMPRESSION = 259,
    TIFFTAG_PLANARCONFIG = 284,
    TIFFTAG_PHOTOMETRIC = 262,
    TIFFTAG_BITSPERSAMPLE = 258,
    TIFFTAG_SAMPLESPERPIXEL = 277
  };
  using tiftagval_t = enum {
    PHOTOMETRIC_MINISBLACK = 1,
    COMPRESSION_NONE = 1,
    PLANARCONFIG_CONTIG = 1
  };
  using ttag_t = uint32_t;

  //-----------------------------------------------------------------------
  /// Open given file name with the given mode. Mode should be "r",
  /// "w", or "a".
  //-----------------------------------------------------------------------

  GeotiffFile(const std::string& Fname, std::string Mode)
    : fname_(Fname, true), mode_(std::move(Mode)), tif(nullptr), gtif(nullptr)
  {
    init();
  }
  GeotiffFile(const GeotiffFile&) = delete;
  GeotiffFile& operator=(const GeotiffFile&) = delete;
  ~GeotiffFile() override;

  //-----------------------------------------------------------------------
  /// Return the file name we have open, as given (to the constructor,
  /// or in the archive this was read from), so it may be relative.
  //-----------------------------------------------------------------------

  const std::string& file_name() const { return fname_.written(); }

  //-----------------------------------------------------------------------
  /// The absolute path of the file we have open (see ArchivePath).
  //-----------------------------------------------------------------------

  const std::string& resolved_file_name() const { return fname_.resolved(); }

  //-----------------------------------------------------------------------
  /// Return mode the file was opened with.
  //-----------------------------------------------------------------------

  const std::string& mode() const { return mode_; }

  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------

  virtual void print(std::ostream& Os) const
  {
    Os << "Geotiff File (low level  class) \n"
       << "  File: " << file_name() << "\n"
       << "  Mode: " << mode() << "\n";
  }
  void set_tiftag(tiftag_t K, int V);
  void set_tiftag(tiftag_t K, const blitz::Array<double, 1>& V);
  void set_key(geokey_t K, geocode_t V);
  void set_key(geokey_t K, double V);
  void set_key(geokey_t K, const std::string& V);
  void write_key();
  template<class T> T get_key(geokey_t K) const;
  bool has_key(geokey_t K) const;
  bool has_tiftag(tiftag_t K) const;
  template<class T> T get_tiftag(tiftag_t K) const;
  static std::string key_name(geokey_t K);
  static std::string key_name_uppercase(geokey_t K);
  static std::string value_name(geokey_t K, geocode_t V);
  static tagtype_t key_type(geokey_t K);
  static const std::vector<geokey_t>& geotiff_tag_ascii();
  static const std::vector<geokey_t>& geotiff_tag_double();
  static const std::vector<geokey_t>& geotiff_tag_short();
  void write_1x1_file();
private:
  void init();
  ArchivePath fname_;
  std::string mode_;
  TIFF* tif;
  GTIF* gtif;
  GeotiffFile() : tif(nullptr), gtif(nullptr) {}
  GEOCAL_SERIALIZABLE_WITH_SPLIT();

  // Temporary
  friend class VicarOgr;
};

template<> GeotiffFile::geocode_t GeotiffFile::get_key(geokey_t K) const;
template<> double GeotiffFile::get_key(geokey_t K) const;
template<> std::string GeotiffFile::get_key(geokey_t K) const;
template<> int GeotiffFile::get_tiftag(tiftag_t K) const;
template<> blitz::Array<double, 1> GeotiffFile::get_tiftag(tiftag_t K) const;
}

GEOCAL_EXPORT_KEY(GeotiffFile);
