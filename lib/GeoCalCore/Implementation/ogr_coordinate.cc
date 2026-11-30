#include "ogr_coordinate.h"
#include <memory>
#include <utility>
#include "planet_coordinate.h"
#include "geocal_serialize_support.h"
#include "ecr.h"
#include <boost/algorithm/string.hpp>
#include <memory>
#include <cpl_string.h>
#include <gdal_version.h>
#include <cmath>
#include <mutex>
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void OgrWrapper::save(Archive& ar,
                      [[maybe_unused]] const unsigned int version) const
{
  GEOCAL_GENERIC_BASE(OgrWrapper);
  std::string wkt_s = wkt();
  bool u = use_traditional_gis_order();
  ar& GEOCAL_NVP2("wkt", wkt_s) & GEOCAL_NVP2("use_traditional_gis_order", u);
}

template<class Archive>
void OgrWrapper::load(Archive& ar, const unsigned int version)
{
  GEOCAL_GENERIC_BASE(OgrWrapper);
  std::string wkt_s;
  ar& GEOCAL_NVP2("wkt", wkt_s);
  // Older version assumed GDAL 2, which doesn't support axis
  // reordering (so use_traditional_gis_order is always true)
  bool u = true;
  if(version > 0)
    ar& GEOCAL_NVP2("use_traditional_gis_order", u);
  init(wkt_s, u);
}

template<class Archive>
void OgrCoordinate::serialize(Archive& ar,
                              [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(GroundCoordinate);
  GEOCAL_BASE(OgrCoordinate, GroundCoordinate);
  ar& GEOCAL_NVP(x) & GEOCAL_NVP(y) & GEOCAL_NVP(z) & GEOCAL_NVP_(ogr);
}

template<class Archive>
void OgrCoordinateConverter::serialize(
    Archive& ar, [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(CoordinateConverter);
  GEOCAL_BASE(OgrCoordinateConverter, CoordinateConverter);
  ar& GEOCAL_NVP_(ogr);
}

GEOCAL_IMPLEMENT(OgrCoordinate);
GEOCAL_IMPLEMENT(OgrCoordinateConverter);
GEOCAL_SPLIT_IMPLEMENT(OgrWrapper);
#endif

//-----------------------------------------------------------------------
/// Geodetic coordinate system, used as base for doing transformation.
//-----------------------------------------------------------------------

std::map<std::string, int> OgrWrapper::name_to_naif;
std::map<int, std::shared_ptr<OGRSpatialReference>> OgrWrapper::naif_to_g_or_pc;
std::map<int, std::shared_ptr<OGRSpatialReference>> OgrWrapper::naif_to_cf;
bool OgrWrapper::init_naif_done = false;

namespace {
// Guards the planet tables above and the OGRSpatialReference objects
// in them, which GDAL doesn't make safe to use from several threads
// even to read. A leaf lock: only GDAL is called while holding it.
std::mutex naif_mutex;
}

//-----------------------------------------------------------------------
/// Set of planets we initialize. Called with naif_mutex held.
//-----------------------------------------------------------------------

void OgrWrapper::init_naif()
{
  if(init_naif_done)
    return;
  auto o1 = std::make_shared<OGRSpatialReference>();
  auto o2 = std::make_shared<OGRSpatialReference>();
  OGRErr status = o1->SetWellKnownGeogCS("WGS84");
  if(status != OGRERR_NONE)
    throw Exception("Call to SetWellKnownGeogCS failed");
  handle_gis_order(*o1, true);
  status = o2->importFromEPSG(4328);
  if(status != OGRERR_NONE)
    throw Exception("Call to importFromEPSG failed");
  handle_gis_order(*o2, true);
  add_spatial_reference_locked("earth", Ecr::EARTH_NAIF_CODE, o1, o2);
  std::string wkt = "GEOGCS[\"Mars 2000\",\
    DATUM[\"D_Mars_2000\",\
        SPHEROID[\"Mars_2000_IAU_IAG\",3396190.0,169.89444722361179]],\
    PRIMEM[\"Greenwich\",0],\
    UNIT[\"Decimal_Degree\",0.0174532925199433]]";
  // Note we use to have a mars cartesian fixed conversion. However,
  // GDAL (version 2.0.2) seems to have trouble converting correctly
  // we have a coordinate system with a spherical mars model. See
  // Issue #19 in github for details on this.
  add_spatial_reference_locked("mars", PlanetConstant::MARS_NAIF_CODE,
                               planetocentric_from_wkt(wkt), nullptr);
  // Newer version of gdal (3.9) doesn't seem to like a flattening
  // between 0 and 1. This is pretty close to sphere, but for now just
  // comment this out. We can try to sort this out if we actually need
  // to work with CERES data again.
  wkt = "GEOGCS[\"GCS_CERES\",\
    DATUM[\"D_CERES\",\
        SPHEROID[\"CERES\",487300,0.0668992407141]],\
    PRIMEM[\"Reference_Meridian\",0],\
    UNIT[\"Decimal_Degree\",0.0174532925199433]]";
  //add_spatial_reference("ceres", PlanetConstant::CERES_NAIF_CODE, wkt);
  wkt = "GEOGCS[\"Moon 2000\",\
    DATUM[\"D_Moon_2000\",\
        SPHEROID[\"Moon_2000_IAU_IAG\",1737400,0]],\
    PRIMEM[\"Reference meridian 0\",0],\
    UNIT[\"Decimal_Degree\",0.0174532925199433]]";
  add_spatial_reference_locked("moon", PlanetConstant::MOON_NAIF_CODE,
                               planetocentric_from_wkt(wkt), nullptr);

  // Can add new planets here. Can also just call
  // add_spatial_reference directly from C++ or python to add a planet
  // without/before updating this code.
  init_naif_done = true;
}

//-----------------------------------------------------------------------
/// Add a planet to the tables. Called with naif_mutex held.
//-----------------------------------------------------------------------

void OgrWrapper::add_spatial_reference_locked(
    const std::string& Name, int Naif_code,
    const std::shared_ptr<OGRSpatialReference>& Geodetic_or_planetocentric,
    const std::shared_ptr<OGRSpatialReference>& Cf)
{
  name_to_naif[Name] = Naif_code;
  naif_to_g_or_pc[Naif_code] = Geodetic_or_planetocentric;
  naif_to_cf[Naif_code] = Cf;
}

//-----------------------------------------------------------------------
/// Planetocentric OGRSpatialReference from a WKT string.
//-----------------------------------------------------------------------

std::shared_ptr<OGRSpatialReference>
OgrWrapper::planetocentric_from_wkt(const std::string& Wkt_planetocentric)
{
  auto o1 = std::make_shared<OGRSpatialReference>();
  OGRErr status = o1->importFromWkt(Wkt_planetocentric.c_str());
  if(status != OGRERR_NONE)
    throw Exception("Call to importFromWkt failed for " + Wkt_planetocentric);
  handle_gis_order(*o1, true);
  return o1;
}

//-----------------------------------------------------------------------
/// Constructor that creates a OGRSpatialReference from a WKT (Well
/// Known Text) string. See class description for information about
/// use_traditional_gis_order
//-----------------------------------------------------------------------

OgrWrapper::OgrWrapper(const std::string& Wkt, bool Use_traditional_gis_order)
{
  init(Wkt, Use_traditional_gis_order);
}

//-----------------------------------------------------------------------
/// Handle Use_traditional_gis_order flag
//-----------------------------------------------------------------------

void OgrWrapper::handle_gis_order(OGRSpatialReference& Ogr,
                                  bool Use_traditional_gis_order)
{
#if (GDAL_VERSION_MAJOR <= 2)
  if(!Use_traditional_gis_order)
    throw Exception(
        "GDAL doesn't support anything other than traditional GIS order before "
        "version 3.0.0. Your GDAL version is " GDAL_RELEASE_NAME);
#else
  if(Use_traditional_gis_order)
    Ogr.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
  else
    Ogr.SetAxisMappingStrategy(OAMS_AUTHORITY_COMPLIANT);
#endif
}

//-----------------------------------------------------------------------
/// Initialize, given a WKT (Well Known Text) string.
//-----------------------------------------------------------------------

void OgrWrapper::init(const std::string& Wkt, bool Use_traditional_gis_order)
{
  std::shared_ptr<OGRSpatialReference> ogr_create =
      std::make_shared<OGRSpatialReference>();
  const char* wkt_str = Wkt.c_str();
  OGRErr status = ogr_create->importFromWkt(&wkt_str);
  if(status != OGRERR_NONE) {
    Exception e;
    e << "Create of OGRSpatialReference failed. "
      << "The WKT (Well Known Text) was:\n"
      << Wkt;
    throw e;
  }
  handle_gis_order(*ogr_create, Use_traditional_gis_order);
  init(ogr_create);
}

//-----------------------------------------------------------------------
/// Constructor, from an existing OGRSpatialReference
//-----------------------------------------------------------------------

OgrWrapper::OgrWrapper(const std::shared_ptr<OGRSpatialReference>& Ogr)
{
  init(Ogr);
}

//-----------------------------------------------------------------------
/// For handling coordinate conversions, we need to have a sample of
/// the Geodetic or Planetocentric spatial reference, and for the earth the
/// ECR coordinates. We need to be able to map a string in the name
/// (e.g., mars) to the NAIF code and spatial references. We have a
/// fixed set defined in geocal, but you may need to add new ones if
/// you are working on a planet we didn't already add this for.
//-----------------------------------------------------------------------

void OgrWrapper::add_spatial_reference(
    const std::string& Name, int Naif_code,
    std::shared_ptr<OGRSpatialReference>& Geodetic_or_planetocentric,
    std::shared_ptr<OGRSpatialReference>& Cf)
{
  std::scoped_lock lock(naif_mutex);
  init_naif();
  add_spatial_reference_locked(Name, Naif_code, Geodetic_or_planetocentric, Cf);
}

//-----------------------------------------------------------------------
/// For handling coordinate conversions, we need to have a sample of
/// the Geodetic or Planetocentric spatial reference, and for the earth the
/// ECR coordinates. We need to be able to map a string in the name
/// (e.g., mars) to the NAIF code and spatial references. We have a
/// fixed set defined in geocal, but you may need to add new ones if
/// you are working on a planet we didn't already add this for.
//-----------------------------------------------------------------------

void OgrWrapper::add_spatial_reference(const std::string& Name, int Naif_code,
                                       const std::string& Wkt_planetocentric)
{
  auto o1 = planetocentric_from_wkt(Wkt_planetocentric);
  std::scoped_lock lock(naif_mutex);
  init_naif();
  add_spatial_reference_locked(Name, Naif_code, o1, nullptr);
}

//-----------------------------------------------------------------------
/// Bulk converter of latitude and longitude to x and y. This is primarily
/// for use with python, in C++ you can just directly use the
/// inverse_transform().
//-----------------------------------------------------------------------

blitz::Array<double, 2> OgrWrapper::lat_lon_coordinate_convert(
    const blitz::Array<double, 1>& latitude,
    const blitz::Array<double, 1>& longitude) const
{
  blitz::Range ra = blitz::Range::all();
  if(latitude.rows() != longitude.rows())
    throw Exception("latitude and longitude need to be the same size");
  blitz::Array<double, 1> x = longitude.copy();
  blitz::Array<double, 1> y = latitude.copy();
  inverse_transform()->Transform(static_cast<std::size_t>(latitude.rows()),
                                 &x(0), &y(0));
  blitz::Array<double, 2> res(x.rows(), 2);
  res(ra, 0) = x;
  res(ra, 1) = y;
  return res;
}

//-----------------------------------------------------------------------
/// Initialize, given a OGRSpatialReference
//-----------------------------------------------------------------------

void OgrWrapper::init(const std::shared_ptr<OGRSpatialReference>& Ogr)
{
  // Our own copy, which GDAL locks for its const functions (they can
  // fill lazy state), so several threads can read it.
  auto ogr_copy = std::make_shared<OGRSpatialReference>();
#if GDAL_VERSION_NUM >= GDAL_COMPUTE_VERSION(3, 10, 0)
  ogr_copy->AssignAndSetThreadSafe(*Ogr);
#else
  *ogr_copy = *Ogr;
#endif
  // The members are only set at the end, so if this throws (a load
  // from an archive calls init on an existing object) the object is
  // left as it was.
  // Held to the end: the transforms below read the shared reference
  // OGRSpatialReference objects in the tables.
  std::scoped_lock lock(naif_mutex);
  init_naif();
  const char* gn = ogr_copy->GetAttrValue("GEOGCS");
  if(!gn)
    gn = ogr_copy->GetAttrValue("GEOCCS");
  std::string gname = gn ? gn : "";
  boost::algorithm::to_lower(gname);
  // A planet name with no table entry (can't happen, every name is
  // added with its code) gives null, the same as no reference.
  auto lookup = [](const auto& Table, int Code) {
    auto i = Table.find(Code);
    return i == Table.end() ? nullptr : i->second.get();
  };
  // Default, if we don't find a planet reference. A name is taken for
  // a planet only if the ellipsoid is also that planet's size (within
  // 2%): bug hunt finding 156, EPSG:4732 "Marshall Islands 1960" (an
  // Earth datum) was taken for Mars by its name.
  int naif_code = Ecr::EARTH_NAIF_CODE;
  OGRErr aerr = OGRERR_NONE;
  double a = ogr_copy->GetSemiMajor(&aerr);
  for(const auto& i : name_to_naif)
    if(gname.contains(i.first)) {
      OGRSpatialReference* pref = lookup(naif_to_g_or_pc, i.second);
      if(pref && aerr == OGRERR_NONE) {
        double a_planet = pref->GetSemiMajor();
        if(std::abs(a - a_planet) > 0.02 * a_planet)
          continue;
      }
      naif_code = i.second;
      break;
    }
  OGRSpatialReference* og = lookup(naif_to_g_or_pc, naif_code);
  OGRSpatialReference* og_cf = lookup(naif_to_cf, naif_code);
  // Create and stash the converts to and from the
  // geodetic/planetocentric and cartesian fixed coordinates. We use
  // this to convert between other coordinate systems.
  auto proto = std::make_shared<Prototype>();
  Transforms& t = proto->t;
  auto create = [](OGRSpatialReference* From, OGRSpatialReference* To,
                   const char* Msg) {
    CtPtr res(OGRCreateCoordinateTransformation(From, To));
    if(!res)
      throw Exception(Msg);
    return res;
  };
  if(og) {
    t.transform =
        create(ogr_copy.get(), og,
               "Couldn't create transformation to geodetic coordinate system");
    t.inverse_transform = create(
        og, ogr_copy.get(),
        "Couldn't create transformation from geodetic coordinate system");
  }
  if(og_cf) {
    t.cf_transform = create(ogr_copy.get(), og_cf,
                            "Couldn't create transformation to cartesian "
                            "fixed coordinate system");
    t.cf_inverse_transform = create(og_cf, ogr_copy.get(),
                                    "Couldn't create transformation from "
                                    "cartesian fixed coordinate system");
  }
  ogr_ = ogr_copy;
  naif_code_ = naif_code;
  prototype_ = proto;
  per_thread_transforms_ =
      PerThread<Transforms>([proto] { return clone_transforms(proto); });
}

//-----------------------------------------------------------------------
/// A thread's copy of the prototype transformations.
//-----------------------------------------------------------------------

std::unique_ptr<OgrWrapper::Transforms>
OgrWrapper::clone_transforms(const std::shared_ptr<Prototype>& P)
{
  auto res = std::make_unique<Transforms>();
  auto clone = [](const CtPtr& T) {
    if(!T)
      return CtPtr();
    CtPtr c(T->Clone());
    if(!c)
      throw Exception("Couldn't clone an OGR coordinate transformation");
    return c;
  };
  std::scoped_lock lock(P->clone_mutex);
  res->transform = clone(P->t.transform);
  res->inverse_transform = clone(P->t.inverse_transform);
  res->cf_transform = clone(P->t.cf_transform);
  res->cf_inverse_transform = clone(P->t.cf_inverse_transform);
  return res;
}
//-----------------------------------------------------------------------
/// Convert from Geodetic to this coordinate system.
//-----------------------------------------------------------------------

void OgrWrapper::coordinate(const Geodetic& G, double& X, double& Y,
                            double& Z) const
{
  if(naif_code() != Ecr::EARTH_NAIF_CODE)
    throw Exception("Can't convert from Geodetic");
  OGRCoordinateTransformation* t = inverse_transform();
  if(!t)
    throw Exception("Not implemented yet");
  X = G.longitude();
  Y = G.latitude();
  Z = G.height_reference_surface();
  if(!t->Transform(1, &X, &Y, &Z))
    throw Exception("Call to OGR Transform failed");
}

//-----------------------------------------------------------------------
/// Convert from Planetocentric to this coordinate system.
//-----------------------------------------------------------------------

void OgrWrapper::coordinate(const Planetocentric& G, double& X, double& Y,
                            double& Z) const
{
  if(naif_code() != G.naif_code())
    throw Exception("Can't convert from Planetocentric");
  OGRCoordinateTransformation* t = inverse_transform();
  if(!t)
    throw Exception("Not implemented yet");
  X = G.longitude();
  Y = G.latitude();
  Z = G.height_reference_surface();
  if(!t->Transform(1, &X, &Y, &Z))
    throw Exception("Call to OGR Transform failed");
}

//-----------------------------------------------------------------------
/// Convert from GroundCoordinate to this coordinate system.
//-----------------------------------------------------------------------

void OgrWrapper::coordinate(const GroundCoordinate& G, double& X, double& Y,
                            double& Z) const
{
  // One lookup of this thread's transformations.
  const Transforms& tr = transforms();
  if(tr.cf_transform) {
    std::shared_ptr<CartesianFixed> cf = G.convert_to_cf();
    if(naif_code() != cf->naif_code()) {
      Exception e;
      e << "Inconsistent NAIF codes.\n"
        << "  G:    " << cf->naif_code() << "\n"
        << "  ogr_: " << naif_code();
      throw e;
    }
    X = cf->position[0];
    Y = cf->position[1];
    Z = cf->position[2];
    if(!tr.cf_inverse_transform->Transform(1, &X, &Y, &Z))
      throw Exception("Call to OGR Transform failed");
    return;
  }
  // y really is first, latitude is y
  G.lat_lon_height(Y, X, Z);
  if(!tr.inverse_transform->Transform(1, &X, &Y, &Z))
    throw Exception("Call to OGR Transform failed");
}

//-----------------------------------------------------------------------
/// Convert from Geodetic to the coordinate system given by Ogr.
//-----------------------------------------------------------------------

OgrCoordinate::OgrCoordinate(const std::shared_ptr<OgrWrapper>& Ogr,
                             const Geodetic& G)
  : ogr_(Ogr)
{
  ogr_->coordinate(G, x, y, z);
}

//-----------------------------------------------------------------------
/// Convert from Planetocentric to the coordinate system given by Ogr.
//-----------------------------------------------------------------------

OgrCoordinate::OgrCoordinate(const std::shared_ptr<OgrWrapper>& Ogr,
                             const Planetocentric& G)
  : ogr_(Ogr)
{
  ogr_->coordinate(G, x, y, z);
}

//-----------------------------------------------------------------------
/// Convert from GroundCoordinate to the coordinate system given by Ogr.
//-----------------------------------------------------------------------

OgrCoordinate::OgrCoordinate(const std::shared_ptr<OgrWrapper>& Ogr,
                             const GroundCoordinate& G)
  : ogr_(Ogr)
{
  ogr_->coordinate(G, x, y, z);
}

//-----------------------------------------------------------------------
/// Create a OgrWrapper for a coordinate system given by the EPSG ID.
/// You can look the EPSG code up for various coordinate systems at
/// http://www.epsg-registry.org
//-----------------------------------------------------------------------

std::shared_ptr<OgrWrapper>
OgrWrapper::from_epsg(int Epsg_id, bool Use_traditional_gis_order)
{
  std::shared_ptr<OGRSpatialReference> ogr =
      std::make_shared<OGRSpatialReference>();
  OGRErr status = ogr->importFromEPSG(Epsg_id);
  if(status != OGRERR_NONE)
    throw Exception("Call to importFromEPSG failed");
  handle_gis_order(*ogr, Use_traditional_gis_order);
  return std::make_shared<OgrWrapper>(ogr);
}

//-----------------------------------------------------------------------
/// Create a OgrWrapper for a coordinate system from a Proj 4 string.
//-----------------------------------------------------------------------

std::shared_ptr<OgrWrapper>
OgrWrapper::from_proj4(const std::string& Proj4_string,
                       bool Use_traditional_gis_order)
{
  std::shared_ptr<OGRSpatialReference> ogr =
      std::make_shared<OGRSpatialReference>();
  OGRErr status = ogr->importFromProj4(Proj4_string.c_str());
  if(status != OGRERR_NONE)
    throw Exception("Call to importFromProj4 failed");
  handle_gis_order(*ogr, Use_traditional_gis_order);
  return std::make_shared<OgrWrapper>(ogr);
}

//-----------------------------------------------------------------------
/// This returns the proj4 string for the projection of the given coordinate.
//-----------------------------------------------------------------------

std::string OgrCoordinate::to_proj4() const
{
  char* res = nullptr;
  OGRErr status = ogr().ogr().exportToProj4(&res);
  std::unique_ptr<char, decltype(&VSIFree)> owner(res, &VSIFree);
  if(status != OGRERR_NONE || !res)
    throw Exception("Can't export the coordinate system to proj4");
  return res;
}

//-----------------------------------------------------------------------
/// If true, then we have OAMS_TRADITIONAL_GIS_ORDER. If false, we
/// have OAMS_AUTHORITY_COMPLIANT. OAMS_CUSTOM is treated as an error,
/// because we don't support that with serialization.
//-----------------------------------------------------------------------

bool OgrWrapper::use_traditional_gis_order() const
{
#if (GDAL_VERSION_MAJOR <= 2)
  return true;
#else
  OSRAxisMappingStrategy s = ogr_->GetAxisMappingStrategy();
  switch(s) {
  case OAMS_TRADITIONAL_GIS_ORDER:
    return true;
  case OAMS_AUTHORITY_COMPLIANT:
    return false;
  default:
    throw Exception(
        "OgrWrapper::use_traditional_gis_order() doesn't handle OAMS_CUSTOM");
  }
#endif
}

//-----------------------------------------------------------------------
/// Destructor.
//-----------------------------------------------------------------------

OgrWrapper::~OgrWrapper() = default;

//-----------------------------------------------------------------------
/// Write out a prettified version of the WKT for ogr_.
//-----------------------------------------------------------------------

std::string OgrWrapper::pretty_wkt() const
{
  char* res = nullptr;
  OGRErr status = ogr_->exportToPrettyWkt(&res);
  std::unique_ptr<char, decltype(&VSIFree)> owner(res, &VSIFree);
  if(status != OGRERR_NONE || !res)
    throw Exception("Can't export the coordinate system to WKT");
  return res;
}

//-----------------------------------------------------------------------
/// Write out a the WKT (Well Known Text) for ogr_.
//-----------------------------------------------------------------------

std::string OgrWrapper::wkt() const
{
  char* res = nullptr;
  OGRErr status = ogr_->exportToWkt(&res);
  std::unique_ptr<char, decltype(&VSIFree)> owner(res, &VSIFree);
  if(status != OGRERR_NONE || !res)
    throw Exception("Can't export the coordinate system to WKT");
  return res;
}

//-----------------------------------------------------------------------
/// Print to stream.
//-----------------------------------------------------------------------

void OgrWrapper::print(std::ostream& Os) const
{
  Os << "OgrWrapper:\n" << pretty_wkt() << "\n";
}

//-----------------------------------------------------------------------
/// When converting to the GEOTIFF header format used by VICAR, this
/// is the value that the PROJECTEDCSTYPEGEOKEY should have. This is
/// just the EPSG id written as text.
//-----------------------------------------------------------------------

std::string OgrWrapper::projected_cs_type_geo_key() const
{
  if(!ogr_->GetAuthorityName("PROJCS") ||
     ogr_->GetAuthorityName("PROJCS") != std::string("EPSG"))
    throw Exception("Right now only support projections that are EPSG.");
  return ogr_->GetAuthorityCode("PROJCS");
}

//-----------------------------------------------------------------------
/// When converting to the GEOTIFF header format used by VICAR, this
/// is the value that the PCSCitationGeoKey should have. This is
/// a short text description of the projection.
//-----------------------------------------------------------------------

std::string OgrWrapper::pcs_citation_geo_key() const
{
  const char* t = ogr_->GetAttrValue("PROJCS");
  if(t)
    return t;
  else
    return "";
}

//-----------------------------------------------------------------------
/// The name of the GEOGCS.
//-----------------------------------------------------------------------

std::string OgrWrapper::geogcs_name() const
{
  const char* t = ogr_->GetAttrValue("GEOGCS");
  if(t)
    return t;
  else
    return "";
}

//-----------------------------------------------------------------------
/// The name of the GEOCCS.
//-----------------------------------------------------------------------

std::string OgrWrapper::geoccs_name() const
{
  const char* t = ogr_->GetAttrValue("GEOCCS");
  if(t)
    return t;
  else
    return "";
}

//-----------------------------------------------------------------------
/// Return latitude in degrees. Latitude is -90 to 90.
///
/// Note that for the earth, the latitude is the standard geodetic
/// latitude. However, by convention other planets use Planetocentric
/// latitude, the equivalent of geocentric latitude for the other
/// planet. This is handled transparently and consistently by the
/// various coordinate classes (e.g., PlanetConstant, OgrCoordinate),
/// but you should be aware of this difference.
//-----------------------------------------------------------------------

double OgrCoordinate::latitude() const
{
  double xr = x, yr = y, zr = z;
  if(ogr_->transform()) {
    int status = ogr_->transform()->Transform(1, &xr, &yr, &zr);
    if(!status)
      throw Exception("Call to OGR Transform failed");
    return yr;
  }
  // Might be able to do this more efficiently, but for now just go
  // through CartesianFixed coordinates.
  std::shared_ptr<CartesianFixed> cf = convert_to_cf();
  return cf->latitude();
}

//-----------------------------------------------------------------------
/// Return longitude in degrees. Longitude is -180 to 180.
//-----------------------------------------------------------------------

double OgrCoordinate::longitude() const
{
  double xr = x, yr = y, zr = z;
  if(ogr_->transform()) {
    int status = ogr_->transform()->Transform(1, &xr, &yr, &zr);
    if(!status)
      throw Exception("Call to OGR Transform failed");
    return xr;
  }
  // Might be able to do this more efficiently, but for now just go
  // through CartesianFixed coordinates.
  std::shared_ptr<CartesianFixed> cf = convert_to_cf();
  return cf->longitude();
}

//-----------------------------------------------------------------------
/// Height above ellipsoid, in meters.
//-----------------------------------------------------------------------

double OgrCoordinate::height_reference_surface() const
{
  double xr = x, yr = y, zr = z;
  if(ogr_->transform()) {
    int status = ogr_->transform()->Transform(1, &xr, &yr, &zr);
    if(!status)
      throw Exception("Call to OGR Transform failed");
    return zr;
  }
  // Might be able to do this more efficiently, but for now just go
  // through CartesianFixed coordinates.
  std::shared_ptr<CartesianFixed> cf = convert_to_cf();
  return cf->height_reference_surface();
}

void OgrCoordinate::lat_lon_height(double& Latitude, double& Longitude,
                                   double& Height_reference_surface) const
{
  double xr = x, yr = y, zr = z;
  if(ogr_->transform()) {
    int status = ogr_->transform()->Transform(1, &xr, &yr, &zr);
    if(!status)
      throw Exception("Call to OGR Transform failed");
    Latitude = yr;
    Longitude = xr;
    Height_reference_surface = zr;
    return;
  }
  // Might be able to do this more efficiently, but for now just go
  // through CartesianFixed coordinates.
  std::shared_ptr<CartesianFixed> cf = convert_to_cf();
  Latitude = cf->latitude();
  Longitude = cf->longitude();
  Height_reference_surface = cf->height_reference_surface();
}

//-----------------------------------------------------------------------
/// Convert to CartesianFixed.
//-----------------------------------------------------------------------

std::shared_ptr<CartesianFixed> OgrCoordinate::convert_to_cf() const
{
  double xr = x, yr = y, zr = z;
  if(ogr_->cf_transform()) {
    int status = ogr_->cf_transform()->Transform(1, &xr, &yr, &zr);
    if(!status)
      throw Exception("Call to OGR Transform failed");
    if(naif_code() == Ecr::EARTH_NAIF_CODE)
      return std::make_shared<Ecr>(xr, yr, zr);
    return std::make_shared<PlanetFixed>(xr, yr, zr, naif_code());
  }
  double lat, lon, h;
  lat_lon_height(lat, lon, h);
  return std::make_shared<PlanetFixed>(
      Planetocentric(lat, lon, h, naif_code()));
}

//-----------------------------------------------------------------------
/// Print to given stream.
//-----------------------------------------------------------------------

void OgrCoordinate::print(std::ostream& Os) const
{
  Os << "OgrCoordinate: " << ogr_->pcs_citation_geo_key() << " : (" << x << ", "
     << y << ", " << z << ")";
}

//-----------------------------------------------------------------------
/// Return the UTM zone number for the coordinate (positive for North,
/// negative for South). If this isn't actually in UTM, then this just
/// returns 0.
//-----------------------------------------------------------------------

int OgrCoordinate::utm_zone() const
{
  int is_north;
  int zone = ogr_->ogr().GetUTMZone(&is_north);
  if(!is_north)
    zone = -zone;
  return zone;
}

//-----------------------------------------------------------------------
/// Convert a GroundCoordinate to UTM. If desired, you can pass in the
/// zone number (use negative number for southern zones), or if left
/// blank we determine the appropriate zone to use.
//-----------------------------------------------------------------------

OgrCoordinate OgrCoordinate::to_utm(const Geodetic& Gc, int zone)
{
  if(zone == -999) {
    zone = static_cast<int>(floor((Gc.longitude() + 180.0) / 6.0 + 1.0));
    // Longitude 180 is the east edge of zone 60, not a zone 61
    zone = std::clamp(zone, 1, 60);
    if(Gc.latitude() < 0)
      zone = -zone;
  }
  std::shared_ptr<OGRSpatialReference> ogr =
      std::make_shared<OGRSpatialReference>();
  ogr->SetWellKnownGeogCS("WGS84");
  ogr->SetUTM((zone > 0 ? zone : -zone), (zone > 0));
  std::shared_ptr<OgrWrapper> ogrw = std::make_shared<OgrWrapper>(ogr);
  return OgrCoordinate(ogrw, Gc);
}

//-----------------------------------------------------------------------
/// Print to given stream.
//-----------------------------------------------------------------------

void OgrCoordinateConverter::print(std::ostream& Os) const
{
  Os << "OgrCoordinateConverter:\n" << ogr_->pretty_wkt() << "\n";
}

//-----------------------------------------------------------------------
/// Test if two CoordinateConverters are the same coordinate system.
//-----------------------------------------------------------------------

bool OgrCoordinateConverter::is_same(const CoordinateConverter& Conv) const
{
  const OgrCoordinateConverter* c =
      dynamic_cast<const OgrCoordinateConverter*>(&Conv);
  if(!c)
    return false;
  return ogr().ogr().IsSame(&c->ogr().ogr());
}

//-----------------------------------------------------------------------
/// Create a converter for UTM. The zone number should be positive for
/// north, negative for south.
//-----------------------------------------------------------------------

std::shared_ptr<OgrCoordinateConverter>
OgrCoordinateConverter::utm_converter(int Zone)
{
  std::shared_ptr<OGRSpatialReference> ogr =
      std::make_shared<OGRSpatialReference>();
  ogr->SetWellKnownGeogCS("WGS84");
  ogr->SetUTM((Zone > 0 ? Zone : -Zone), (Zone > 0));
#if (GDAL_VERSION_MAJOR >= 3)
  ogr->SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
#endif
  std::shared_ptr<OgrWrapper> ogrw = std::make_shared<OgrWrapper>(ogr);
  return std::make_shared<OgrCoordinateConverter>(ogrw);
}
