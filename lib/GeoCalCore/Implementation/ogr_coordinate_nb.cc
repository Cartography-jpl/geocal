// Python bindings for ogr_coordinate.h, planet_coordinate.h (converted from ogr_coordinate.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "ogr_coordinate.h"
#include "planet_coordinate.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_ogr_coordinate(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::OgrWrapper");
    nb::class_<OgrWrapper> c(m, "OgrWrapper", doc());
    c.def(nb::new_([](const std::string& Wkt, bool Use_traditional_gis_order) {
            return std::make_shared<OgrWrapper>(Wkt, Use_traditional_gis_order);
          }),
          "Wkt"_a, "Use_traditional_gis_order"_a = true);
    c.def(nb::new_([](const std::shared_ptr<OGRSpatialReference>& Ogr) {
            return std::make_shared<OgrWrapper>(Ogr);
          }),
          "Ogr"_a);
    c.def_static("add_spatial_reference",
                 nb::overload_cast<const std::string&, int,
                                   std::shared_ptr<OGRSpatialReference>&,
                                   std::shared_ptr<OGRSpatialReference>&>(
                     &OgrWrapper::add_spatial_reference),
                 "Name"_a, "Naif_code"_a, "Geodetic_or_planetocentric"_a,
                 "Cf"_a, doc("add_spatial_reference"));
    c.def_static("add_spatial_reference",
                 nb::overload_cast<const std::string&, int, const std::string&>(
                     &OgrWrapper::add_spatial_reference),
                 "Name"_a, "Naif_code"_a, "Wkt_planetocentric"_a,
                 doc("add_spatial_reference"));
    c.def_static("from_epsg", &OgrWrapper::from_epsg, "Epsg_id"_a,
                 "Use_traditional_gis_order"_a = true, doc("from_epsg"));
    c.def_static("from_proj4", &OgrWrapper::from_proj4, "Proj4_string"_a,
                 "Use_traditional_gis_order"_a = true, doc("from_proj4"));
    c.def("lat_lon_coordinate_convert", &OgrWrapper::lat_lon_coordinate_convert,
          "Lat"_a, "Lon"_a, doc("lat_lon_coordinate_convert"));
    c.def_prop_ro("ogr", nb::overload_cast<>(&OgrWrapper::ogr_ptr, nb::const_),
                  doc("ogr_ptr"));
    c.def_prop_ro("transform",
                  nb::overload_cast<>(&OgrWrapper::transform, nb::const_),
                  doc("transform"));
    c.def_prop_ro(
        "inverse_transform",
        nb::overload_cast<>(&OgrWrapper::inverse_transform, nb::const_),
        doc("inverse_transform"));
    c.def_prop_ro("cf_transform",
                  nb::overload_cast<>(&OgrWrapper::cf_transform, nb::const_),
                  doc("cf_transform"));
    c.def_prop_ro(
        "cf_inverse_transform",
        nb::overload_cast<>(&OgrWrapper::cf_inverse_transform, nb::const_),
        doc("cf_inverse_transform"));
    c.def_prop_ro(
        "projected_cs_type_geo_key",
        nb::overload_cast<>(&OgrWrapper::projected_cs_type_geo_key, nb::const_),
        doc("projected_cs_type_geo_key"));
    c.def_prop_ro(
        "pcs_citation_geo_key",
        nb::overload_cast<>(&OgrWrapper::pcs_citation_geo_key, nb::const_),
        doc("pcs_citation_geo_key"));
    c.def_prop_ro(
        "use_traditional_gis_order",
        nb::overload_cast<>(&OgrWrapper::use_traditional_gis_order, nb::const_),
        doc("use_traditional_gis_order"));
    c.def_prop_ro("geogcs_name",
                  nb::overload_cast<>(&OgrWrapper::geogcs_name, nb::const_),
                  doc("geogcs_name"));
    c.def_prop_ro("wkt", nb::overload_cast<>(&OgrWrapper::wkt, nb::const_),
                  doc("wkt"));
    c.def_prop_ro("pretty_wkt",
                  nb::overload_cast<>(&OgrWrapper::pretty_wkt, nb::const_),
                  doc("pretty_wkt"));
    c.def_prop_ro("naif_code",
                  nb::overload_cast<>(&OgrWrapper::naif_code, nb::const_),
                  doc("naif_code"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<OgrWrapper>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::OgrCoordinate");
    nb::class_<OgrCoordinate, GroundCoordinate> c(m, "OgrCoordinate", doc());
    c.def(nb::new_([](const std::shared_ptr<OgrWrapper>& Ogr, double x,
                      double y, double z) {
            return std::make_shared<OgrCoordinate>(Ogr, x, y, z);
          }),
          "Ogr"_a, "x"_a, "y"_a, "z"_a);
    c.def(
        nb::new_([](const std::shared_ptr<OgrWrapper>& Ogr, const Geodetic& G) {
          return std::make_shared<OgrCoordinate>(Ogr, G);
        }),
        "Ogr"_a, "G"_a);
    c.def(nb::new_([](const std::shared_ptr<OgrWrapper>& Ogr,
                      const GroundCoordinate& G) {
            return std::make_shared<OgrCoordinate>(Ogr, G);
          }),
          "Ogr"_a, "G"_a);
    c.def(nb::new_([](const std::shared_ptr<OgrWrapper>& Ogr,
                      const Planetocentric& G) {
            return std::make_shared<OgrCoordinate>(Ogr, G);
          }),
          "Ogr"_a, "G"_a);
    c.def("convert_to_cf", &OgrCoordinate::convert_to_cf, doc("convert_to_cf"));
    c.def("to_proj4", &OgrCoordinate::to_proj4, doc("to_proj4"));
    c.def("naif_code", &OgrCoordinate::naif_code, doc("naif_code"));
    c.def_static("to_utm", &OgrCoordinate::to_utm, "Gc"_a, "zone"_a = -999,
                 doc("to_utm"));
    c.def_prop_ro("ogr",
                  nb::overload_cast<>(&OgrCoordinate::ogr_ptr, nb::const_),
                  doc("ogr_ptr"));
    c.def_prop_ro("utm_zone",
                  nb::overload_cast<>(&OgrCoordinate::utm_zone, nb::const_),
                  doc("utm_zone"));
    c.def_rw("x", &OgrCoordinate::x);
    c.def_rw("y", &OgrCoordinate::y);
    c.def_rw("z", &OgrCoordinate::z);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<OgrCoordinate>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::OgrCoordinateConverter");
    nb::class_<OgrCoordinateConverter, CoordinateConverter> c(
        m, "OgrCoordinateConverter", doc());
    c.def(nb::new_([](std::shared_ptr<OgrWrapper> Ogr) {
            return std::make_shared<OgrCoordinateConverter>(Ogr);
          }),
          "Ogr"_a);
    c.def("convert_from_coordinate",
          &OgrCoordinateConverter::convert_from_coordinate, "X"_a, "Y"_a,
          "Height"_a = 0, doc("convert_from_coordinate"));
    c.def("convert_to_coordinate",
          nb::overload_cast<const GroundCoordinate&, double&, double&, double&>(
              &OgrCoordinateConverter::convert_to_coordinate, nb::const_),
          "Gc"_a, "X"_a, "Y"_a, "Height"_a, doc("convert_to_coordinate"));
    c.def_static("utm_converter", &OgrCoordinateConverter::utm_converter,
                 "Zone"_a, doc("utm_converter"));
    c.def_prop_ro(
        "ogr",
        nb::overload_cast<>(&OgrCoordinateConverter::ogr_ptr, nb::const_),
        doc("ogr_ptr"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<OgrCoordinateConverter>();
  }
}
