#pragma once
#include "ground_coordinate.h"
#include "coordinate_converter.h"
#include "geodetic.h"
#include "per_thread.h"
#include <ogr_spatialref.h>
#include <memory>
#include <mutex>
#include <boost/utility.hpp>

namespace GeoCal {
class Planetocentric;

/****************************************************************/ /**
  This is a wrapper around the OGRSpatialReference class. We hold onto
  a OGRSpatialReference class and a transformation from that
  coordinate system to the Geodetic coordinate system. This class
  handles the lifetime of these objects. This is separated out from
  OgrCoordinate because typically we'll have lots of OgrCoordinates
  that have the same OgrWrapper.

  Note a complication in axis ordering. The WKT changed to include
  axis ordering, see https://trac.osgeo.org/gdal/wiki/rfc20_srs_axes
  and https://trac.osgeo.org/gdal/wiki/rfc73_proj6_wkt2_srsbarn
  (axis ordering section). This change took place in GDAL 3. All
  our code was written before this change, so in lots of places 
  we assume the old behavior. Our low level coordinate code doesn't
  actually care, but anything using this likely makes assumptions
  about what the order is. We also will need to support GDAL 2 for
  sometime in addition got GDAL 3.

  So we don't break a lot of existing code, we take a 
  "use_traditional_gis_order" flag. If this is true, we use the
  OAMS_TRADITIONAL_GIS_ORDER. false is an error if we are using gdal
  older than version 3 (since it isn't supported with gdal 2),
  otherwise we use OAMS_AUTHORITY_COMPLIANT. At some point we can just
  directly take the GDAL enumeration, but since this is in GDAL 3 only
  we instead take a boolean that can be use with 2.

  We don't directly support OAMS_CUSTOM, although you can pass a 
  OGRSpatialReference directly with that. However, serialization isn't
  currently supported for OAMS_CUSTOM. We could add that if needed, we
  just need to think through how to save that. For now, I don't see
  much of a need for that.

  Thread safety: the const functions can be called from several
  threads at once (and so OgrCoordinate and OgrCoordinateConverter
  using one OgrWrapper). GDAL's OGRCoordinateTransformation objects
  aren't thread safe, so each thread gets its own copy of the four
  transformations (cloned from ones made in the constructor, the
  first time the thread uses them); the transform functions return
  the calling thread's. The OGRSpatialReference is our own copy of the
  one given to the constructor (so ogr_ptr() isn't that pointer, and
  changing that one afterwards doesn't change the wrapper), which GDAL
  locks for its const functions (GDAL 3.10 and later; before, a plain
  copy, so don't call the const functions from several threads).
  add_spatial_reference can be called at any time: the shared planet
  tables have a lock. Creating an OgrWrapper holds that lock, so
  creation is serialized process wide: create them before the parallel
  work, not per block. A thread's first use clones the
  transformations, so a new thread pays that once per OgrWrapper.
  add_spatial_reference with OGRSpatialReference objects keeps them in
  the tables, so don't use those objects afterwards.
*******************************************************************/

class OgrWrapper : public Printable<OgrWrapper> {
public:
  GEOCAL_THREAD_SAFE(OgrWrapper)
  explicit OgrWrapper(const std::string& Wkt,
                      bool Use_traditional_gis_order = true);
  explicit OgrWrapper(const std::shared_ptr<OGRSpatialReference>& Ogr);
  static std::shared_ptr<OgrWrapper>
  from_epsg(int Epsg_id, bool Use_traditional_gis_order = true);
  static std::shared_ptr<OgrWrapper>
  from_proj4(const std::string& Proj4_string,
             bool Use_traditional_gis_order = true);
  static void add_spatial_reference(
      const std::string& Name, int Naif_code,
      std::shared_ptr<OGRSpatialReference>& Geodetic_or_planetocentric,
      std::shared_ptr<OGRSpatialReference>& Cf);
  static void add_spatial_reference(const std::string& Name, int Naif_code,
                                    const std::string& Wkt_planetocentric);
  OgrWrapper(const OgrWrapper&) = delete;
  OgrWrapper& operator=(const OgrWrapper&) = delete;
  ~OgrWrapper() override;

  //-----------------------------------------------------------------------
  /// Return underlying OGRSpatialReference.
  //-----------------------------------------------------------------------

  const OGRSpatialReference& ogr() const { return *ogr_; }
  const std::shared_ptr<OGRSpatialReference>& ogr_ptr() const { return ogr_; }

  //-----------------------------------------------------------------------
  /// Return transformation that takes us from our coordinate system to
  /// Geodetic/Planetocentric.
  ///
  /// The transformations returned are the calling thread's own copy:
  /// use them only in that thread, while this object exists. (They
  /// aren't const, since GDAL's Transform isn't.)
  //-----------------------------------------------------------------------

  OGRCoordinateTransformation* transform() const
  {
    return transforms().transform.get();
  }

  //-----------------------------------------------------------------------
  /// Return inverse of transform(). This goes from
  /// Geodetic/Planetocentric to our coordinate system.
  //-----------------------------------------------------------------------

  OGRCoordinateTransformation* inverse_transform() const
  {
    return transforms().inverse_transform.get();
  }

  //-----------------------------------------------------------------------
  /// Return transformation that takes us from our coordinate system to
  /// CartesianFixed. Is null for other planets.
  //-----------------------------------------------------------------------

  OGRCoordinateTransformation* cf_transform() const
  {
    return transforms().cf_transform.get();
  }

  //-----------------------------------------------------------------------
  /// Return inverse of cf_transform(). This goes from CartesianFixed to our
  /// coordinate system. Is null for other planets
  //-----------------------------------------------------------------------

  OGRCoordinateTransformation* cf_inverse_transform() const
  {
    return transforms().cf_inverse_transform.get();
  }

  //-----------------------------------------------------------------------
  /// Convert a point to this coordinate system, giving X, Y and Z in
  /// its units. This is what the OgrCoordinate constructors do,
  /// without making an OgrCoordinate (which holds a shared_ptr to this
  /// object; copying it on every point is a shared atomic count when
  /// several threads convert with the same OgrWrapper).
  //-----------------------------------------------------------------------

  void coordinate(const Geodetic& G, double& X, double& Y, double& Z) const;
  void coordinate(const Planetocentric& G, double& X, double& Y,
                  double& Z) const;
  void coordinate(const GroundCoordinate& G, double& X, double& Y,
                  double& Z) const;

  std::string pretty_wkt() const;
  std::string wkt() const;
  void print(std::ostream& Os) const;
  std::string projected_cs_type_geo_key() const;
  std::string pcs_citation_geo_key() const;
  std::string geogcs_name() const;
  std::string geoccs_name() const;
  bool use_traditional_gis_order() const;

  blitz::Array<double, 2>
  lat_lon_coordinate_convert(const blitz::Array<double, 1>& Lat,
                             const blitz::Array<double, 1>& Lon) const;

  //-----------------------------------------------------------------------
  /// Return the NAIF code for the planet this coordinate is for.
  //-----------------------------------------------------------------------

  int naif_code() const { return naif_code_; }
protected:
  OgrWrapper() = default;
private:
  void init(const std::shared_ptr<OGRSpatialReference>& Ogr);
  void init(const std::string& Wkt, bool use_traditional_gis_order);
  static void handle_gis_order(OGRSpatialReference& Ogr,
                               bool Use_traditional_gis_order);
  std::shared_ptr<OGRSpatialReference> ogr_;
  // GDAL frees these with DestroyCT.
  struct DestroyCt {
    void operator()(OGRCoordinateTransformation* T) const
    {
      OGRCoordinateTransformation::DestroyCT(T);
    }
  };
  using CtPtr = std::unique_ptr<OGRCoordinateTransformation, DestroyCt>;
  struct Transforms {
    CtPtr transform;
    CtPtr inverse_transform;
    CtPtr cf_transform;
    CtPtr cf_inverse_transform;
  };
  // The transformations made by init, only used to clone each
  // thread's copy. The mutex makes the clones one at a time, since a
  // clone reads the prototype.
  struct Prototype {
    Transforms t;
    std::mutex clone_mutex;
  };
  static std::unique_ptr<Transforms>
  clone_transforms(const std::shared_ptr<Prototype>& P);
  std::shared_ptr<Prototype> prototype_;
  PerThread<Transforms> per_thread_transforms_;
  const Transforms& transforms() const { return per_thread_transforms_.get(); }
  int naif_code_{};
  static void init_naif();
  static void add_spatial_reference_locked(
      const std::string& Name, int Naif_code,
      const std::shared_ptr<OGRSpatialReference>& Geodetic_or_planetocentric,
      const std::shared_ptr<OGRSpatialReference>& Cf);
  static std::shared_ptr<OGRSpatialReference>
  planetocentric_from_wkt(const std::string& Wkt_planetocentric);
  // The planet tables, guarded by a mutex in ogr_coordinate.cc.
  static bool init_naif_done;
  static std::map<std::string, int> name_to_naif;
  static std::map<int, std::shared_ptr<OGRSpatialReference>> naif_to_g_or_pc;
  static std::map<int, std::shared_ptr<OGRSpatialReference>> naif_to_cf;
  GEOCAL_SERIALIZABLE_SPLIT();
};

/****************************************************************/ /**
  This is a ground coordinate, implemented by the OGRSpatialReference
  class supplied with GDAL. This class is particularly useful for
  working with GdalMapProjectedImage or VicarMapProjectedImage. The
  OGRSpatialReference can work with a number of ways of describing a
  coordinate system, including Well Known Text format (WKT) of the
  OpenGIS Transformation specification and the EPSG specification.
  Note in particular the EPSG specification is what is used by
  geotiff, the format used by the AFIDS system.

  You can see the documentation for OGRSpatialReference at
  http://www.gdal.org/ogr/osr_tutorial.html.

  See note in OgrWrapper about axis order.
*******************************************************************/

class OgrCoordinate : public GroundCoordinate {
public:
  //-----------------------------------------------------------------------
  /// Constructor. X, Y, and Z are in whatever coordinates Ogr are in.
  //-----------------------------------------------------------------------

  OgrCoordinate(const std::shared_ptr<OgrWrapper>& Ogr, double X, double Y,
                double Z)
    : x(X), y(Y), z(Z), ogr_(Ogr)
  {
  }
  OgrCoordinate(const std::shared_ptr<OgrWrapper>& Ogr, const Geodetic& G);
  OgrCoordinate(const std::shared_ptr<OgrWrapper>& Ogr,
                const Planetocentric& G);
  OgrCoordinate(const std::shared_ptr<OgrWrapper>& Ogr,
                const GroundCoordinate& G);

  double latitude() const override;
  double longitude() const override;
  double height_reference_surface() const override;
  void lat_lon_height(double& Latitude, double& Longitude,
                      double& Height_reference_surface) const override;
  std::string to_proj4() const;

  //-----------------------------------------------------------------------
  /// Convert to CartesianFixed.
  //-----------------------------------------------------------------------

  std::shared_ptr<CartesianFixed> convert_to_cf() const override;
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// Underlying OgrWrapper
  //-----------------------------------------------------------------------

  const OgrWrapper& ogr() const { return *ogr_; }

  //-----------------------------------------------------------------------
  /// Underlying OgrWrapper
  //-----------------------------------------------------------------------

  const std::shared_ptr<OgrWrapper>& ogr_ptr() const { return ogr_; }

  //-----------------------------------------------------------------------
  /// X coordinate, in coordinate system given by ogr.
  //-----------------------------------------------------------------------

  double x{};

  //-----------------------------------------------------------------------
  /// Y coordinate, in coordinate system given by ogr.
  //-----------------------------------------------------------------------

  double y{};

  //-----------------------------------------------------------------------
  /// Z coordinate, in coordinate system given by ogr.
  //-----------------------------------------------------------------------

  double z{};

  int utm_zone() const;

  int naif_code() const override { return ogr_->naif_code(); }
  static OgrCoordinate to_utm(const Geodetic& Gc, int zone = -999);
protected:
  OgrCoordinate() = default;
private:
  std::shared_ptr<OgrWrapper> ogr_;
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a CoordinateConverter for working with OgrCoordinates.

  See note in OgrWrap about axis order.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class OgrCoordinateConverter : public CoordinateConverter {
public:
  GEOCAL_THREAD_SAFE(OgrCoordinateConverter)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    thread_safety_add(Res, ogr_);
  }
  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit OgrCoordinateConverter(const std::shared_ptr<OgrWrapper>& Ogr)
    : ogr_(Ogr)
  {
  }

  bool is_same(const CoordinateConverter& Conv) const override;

  //-----------------------------------------------------------------------
  /// Underlying OgrWrapper
  //-----------------------------------------------------------------------

  const OgrWrapper& ogr() const { return *ogr_; }

  //-----------------------------------------------------------------------
  /// Underlying OgrWrapper
  //-----------------------------------------------------------------------

  const std::shared_ptr<OgrWrapper>& ogr_ptr() const { return ogr_; }

  //-----------------------------------------------------------------------
  /// Create a OgrCoordinate. X, Y, and Height are in whatever X, Y,
  /// and Z are for the underlying OgrWrapper projection.
  //-----------------------------------------------------------------------

  std::shared_ptr<GroundCoordinate>
  convert_from_coordinate(double X, double Y, double Height = 0) const override
  {
    return std::shared_ptr<GroundCoordinate>(
        new OgrCoordinate(ogr_, X, Y, Height));
  }

  //-----------------------------------------------------------------------
  /// Convert to OgrCoordinate. X, Y and Height are in whatever X, Y and
  /// Z are for the underlying OgrWrapper.
  //-----------------------------------------------------------------------

  void convert_to_coordinate(const GroundCoordinate& Gc, double& X, double& Y,
                             double& Height) const override
  {
    // Handle special case of GroundCoordinate already being in the
    // same coordinate system as ogr_. This is pretty common usage, so it is
    // worth checking.
    if(!native_coordinate(Gc, X, Y, Height))
      ogr_->coordinate(Gc, X, Y, Height);
  }
  bool native_coordinate(const GroundCoordinate& Gc, double& X, double& Y,
                         double& Height) const override
  {
    const auto* ogr_c = dynamic_cast<const OgrCoordinate*>(&Gc);
    if(!ogr_c || ogr_c->ogr_ptr().get() != ogr_.get())
      return false;
    X = ogr_c->x;
    Y = ogr_c->y;
    Height = ogr_c->z;
    return true;
  }
  void convert_to_coordinate(const Geodetic& Gc, double& X, double& Y,
                             double& Height) const override
  {
    ogr_->coordinate(Gc, X, Y, Height);
  }

  void print(std::ostream& Os) const override;
  static std::shared_ptr<OgrCoordinateConverter> utm_converter(int Zone);
protected:
  OgrCoordinateConverter() = default;
private:
  std::shared_ptr<OgrWrapper> ogr_;
  GEOCAL_SERIALIZABLE();
};

}

GEOCAL_EXPORT_KEY(OgrWrapper);
GEOCAL_CLASS_VERSION(OgrWrapper, 1);
GEOCAL_EXPORT_KEY(OgrCoordinate);
GEOCAL_EXPORT_KEY(OgrCoordinateConverter);
