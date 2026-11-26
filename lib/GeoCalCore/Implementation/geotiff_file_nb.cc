// Python bindings for geotiff_file.h (converted from geotiff_file.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geotiff_file.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_geotiff_file(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GeotiffFile");
    nb::class_<GeotiffFile> c(m, "GeotiffFile", doc(), nb::dynamic_attr(),
                              nb::is_weak_referenceable());
    c.attr("GTModelTypeGeoKey") =
        static_cast<int>(GeotiffFile::GTModelTypeGeoKey);
    c.attr("GTRasterTypeGeoKey") =
        static_cast<int>(GeotiffFile::GTRasterTypeGeoKey);
    c.attr("GTCitationGeoKey") =
        static_cast<int>(GeotiffFile::GTCitationGeoKey);
    c.attr("GeographicTypeGeoKey") =
        static_cast<int>(GeotiffFile::GeographicTypeGeoKey);
    c.attr("GeogCitationGeoKey") =
        static_cast<int>(GeotiffFile::GeogCitationGeoKey);
    c.attr("GeogGeodeticDatumGeoKey") =
        static_cast<int>(GeotiffFile::GeogGeodeticDatumGeoKey);
    c.attr("GeogPrimeMeridianGeoKey") =
        static_cast<int>(GeotiffFile::GeogPrimeMeridianGeoKey);
    c.attr("GeogLinearUnitsGeoKey") =
        static_cast<int>(GeotiffFile::GeogLinearUnitsGeoKey);
    c.attr("GeogLinearUnitSizeGeoKey") =
        static_cast<int>(GeotiffFile::GeogLinearUnitSizeGeoKey);
    c.attr("GeogAngularUnitsGeoKey") =
        static_cast<int>(GeotiffFile::GeogAngularUnitsGeoKey);
    c.attr("GeogAngularUnitSizeGeoKey") =
        static_cast<int>(GeotiffFile::GeogAngularUnitSizeGeoKey);
    c.attr("GeogEllipsoidGeoKey") =
        static_cast<int>(GeotiffFile::GeogEllipsoidGeoKey);
    c.attr("GeogSemiMajorAxisGeoKey") =
        static_cast<int>(GeotiffFile::GeogSemiMajorAxisGeoKey);
    c.attr("GeogSemiMinorAxisGeoKey") =
        static_cast<int>(GeotiffFile::GeogSemiMinorAxisGeoKey);
    c.attr("GeogInvFlatteningGeoKey") =
        static_cast<int>(GeotiffFile::GeogInvFlatteningGeoKey);
    c.attr("GeogAzimuthUnitsGeoKey") =
        static_cast<int>(GeotiffFile::GeogAzimuthUnitsGeoKey);
    c.attr("GeogPrimeMeridianLongGeoKey") =
        static_cast<int>(GeotiffFile::GeogPrimeMeridianLongGeoKey);
    c.attr("ProjectedCSTypeGeoKey") =
        static_cast<int>(GeotiffFile::ProjectedCSTypeGeoKey);
    c.attr("PCSCitationGeoKey") =
        static_cast<int>(GeotiffFile::PCSCitationGeoKey);
    c.attr("ProjectionGeoKey") =
        static_cast<int>(GeotiffFile::ProjectionGeoKey);
    c.attr("ProjCoordTransGeoKey") =
        static_cast<int>(GeotiffFile::ProjCoordTransGeoKey);
    c.attr("ProjLinearUnitsGeoKey") =
        static_cast<int>(GeotiffFile::ProjLinearUnitsGeoKey);
    c.attr("ProjLinearUnitSizeGeoKey") =
        static_cast<int>(GeotiffFile::ProjLinearUnitSizeGeoKey);
    c.attr("ProjStdParallel1GeoKey") =
        static_cast<int>(GeotiffFile::ProjStdParallel1GeoKey);
    c.attr("ProjStdParallelGeoKey") =
        static_cast<int>(GeotiffFile::ProjStdParallelGeoKey);
    c.attr("ProjStdParallel2GeoKey") =
        static_cast<int>(GeotiffFile::ProjStdParallel2GeoKey);
    c.attr("ProjNatOriginLongGeoKey") =
        static_cast<int>(GeotiffFile::ProjNatOriginLongGeoKey);
    c.attr("ProjOriginLongGeoKey") =
        static_cast<int>(GeotiffFile::ProjOriginLongGeoKey);
    c.attr("ProjNatOriginLatGeoKey") =
        static_cast<int>(GeotiffFile::ProjNatOriginLatGeoKey);
    c.attr("ProjOriginLatGeoKey") =
        static_cast<int>(GeotiffFile::ProjOriginLatGeoKey);
    c.attr("ProjFalseEastingGeoKey") =
        static_cast<int>(GeotiffFile::ProjFalseEastingGeoKey);
    c.attr("ProjFalseNorthingGeoKey") =
        static_cast<int>(GeotiffFile::ProjFalseNorthingGeoKey);
    c.attr("ProjFalseOriginLongGeoKey") =
        static_cast<int>(GeotiffFile::ProjFalseOriginLongGeoKey);
    c.attr("ProjFalseOriginLatGeoKey") =
        static_cast<int>(GeotiffFile::ProjFalseOriginLatGeoKey);
    c.attr("ProjFalseOriginEastingGeoKey") =
        static_cast<int>(GeotiffFile::ProjFalseOriginEastingGeoKey);
    c.attr("ProjFalseOriginNorthingGeoKey") =
        static_cast<int>(GeotiffFile::ProjFalseOriginNorthingGeoKey);
    c.attr("ProjCenterLongGeoKey") =
        static_cast<int>(GeotiffFile::ProjCenterLongGeoKey);
    c.attr("ProjCenterLatGeoKey") =
        static_cast<int>(GeotiffFile::ProjCenterLatGeoKey);
    c.attr("ProjCenterEastingGeoKey") =
        static_cast<int>(GeotiffFile::ProjCenterEastingGeoKey);
    c.attr("ProjCenterNorthingGeoKey") =
        static_cast<int>(GeotiffFile::ProjCenterNorthingGeoKey);
    c.attr("ProjScaleAtNatOriginGeoKey") =
        static_cast<int>(GeotiffFile::ProjScaleAtNatOriginGeoKey);
    c.attr("ProjScaleAtOriginGeoKey") =
        static_cast<int>(GeotiffFile::ProjScaleAtOriginGeoKey);
    c.attr("ProjScaleAtCenterGeoKey") =
        static_cast<int>(GeotiffFile::ProjScaleAtCenterGeoKey);
    c.attr("ProjAzimuthAngleGeoKey") =
        static_cast<int>(GeotiffFile::ProjAzimuthAngleGeoKey);
    c.attr("ProjStraightVertPoleLongGeoKey") =
        static_cast<int>(GeotiffFile::ProjStraightVertPoleLongGeoKey);
    c.attr("ProjRectifiedGridAngleGeoKey") =
        static_cast<int>(GeotiffFile::ProjRectifiedGridAngleGeoKey);
    c.attr("VerticalCSTypeGeoKey") =
        static_cast<int>(GeotiffFile::VerticalCSTypeGeoKey);
    c.attr("VerticalCitationGeoKey") =
        static_cast<int>(GeotiffFile::VerticalCitationGeoKey);
    c.attr("VerticalDatumGeoKey") =
        static_cast<int>(GeotiffFile::VerticalDatumGeoKey);
    c.attr("VerticalUnitsGeoKey") =
        static_cast<int>(GeotiffFile::VerticalUnitsGeoKey);
    c.attr("TYPE_BYTE") = static_cast<int>(GeotiffFile::TYPE_BYTE);
    c.attr("TYPE_SHORT") = static_cast<int>(GeotiffFile::TYPE_SHORT);
    c.attr("TYPE_LONG") = static_cast<int>(GeotiffFile::TYPE_LONG);
    c.attr("TYPE_RATIONAL") = static_cast<int>(GeotiffFile::TYPE_RATIONAL);
    c.attr("TYPE_ASCII") = static_cast<int>(GeotiffFile::TYPE_ASCII);
    c.attr("TYPE_FLOAT") = static_cast<int>(GeotiffFile::TYPE_FLOAT);
    c.attr("TYPE_DOUBLE") = static_cast<int>(GeotiffFile::TYPE_DOUBLE);
    c.attr("TYPE_SBYTE") = static_cast<int>(GeotiffFile::TYPE_SBYTE);
    c.attr("TYPE_SSHORT") = static_cast<int>(GeotiffFile::TYPE_SSHORT);
    c.attr("TYPE_SLONG") = static_cast<int>(GeotiffFile::TYPE_SLONG);
    c.attr("TYPE_UNKNOWN") = static_cast<int>(GeotiffFile::TYPE_UNKNOWN);
    c.attr("TIFFTAG_GEOPIXELSCALE") =
        static_cast<int>(GeotiffFile::TIFFTAG_GEOPIXELSCALE);
    c.attr("TIFFTAG_GEOTIEPOINTS") =
        static_cast<int>(GeotiffFile::TIFFTAG_GEOTIEPOINTS);
    c.attr("TIFFTAG_GEOTRANSMATRIX") =
        static_cast<int>(GeotiffFile::TIFFTAG_GEOTRANSMATRIX);
    c.attr("TIFFTAG_IMAGEWIDTH") =
        static_cast<int>(GeotiffFile::TIFFTAG_IMAGEWIDTH);
    c.attr("TIFFTAG_IMAGELENGTH") =
        static_cast<int>(GeotiffFile::TIFFTAG_IMAGELENGTH);
    c.attr("TIFFTAG_COMPRESSION") =
        static_cast<int>(GeotiffFile::TIFFTAG_COMPRESSION);
    c.attr("TIFFTAG_PLANARCONFIG") =
        static_cast<int>(GeotiffFile::TIFFTAG_PLANARCONFIG);
    c.attr("TIFFTAG_PHOTOMETRIC") =
        static_cast<int>(GeotiffFile::TIFFTAG_PHOTOMETRIC);
    c.attr("TIFFTAG_BITSPERSAMPLE") =
        static_cast<int>(GeotiffFile::TIFFTAG_BITSPERSAMPLE);
    c.attr("TIFFTAG_SAMPLESPERPIXEL") =
        static_cast<int>(GeotiffFile::TIFFTAG_SAMPLESPERPIXEL);
    c.def(nb::new_([](const std::string& Fname, const std::string& Mode) {
            return std::make_shared<GeotiffFile>(Fname, Mode);
          }),
          "Fname"_a, "Mode"_a);
    // The keys are anonymous enums (GeotiffFile::tiftag_t, geokey_t), bound
    // as the integer class attributes above: python passes an int.
    c.def(
        "set_tiftag",
        [](GeotiffFile& self, int K, int V) {
          self.set_tiftag(static_cast<GeotiffFile::tiftag_t>(K), V);
        },
        "K"_a, "V"_a, doc("set_tiftag"));
    c.def(
        "set_tiftag",
        [](GeotiffFile& self, int K, const blitz::Array<double, 1>& V) {
          self.set_tiftag(static_cast<GeotiffFile::tiftag_t>(K), V);
        },
        "K"_a, "V"_a, doc("set_tiftag"));
    c.def(
        "set_key",
        [](GeotiffFile& self, int K, GeotiffFile::geocode_t V) {
          self.set_key(static_cast<GeotiffFile::geokey_t>(K), V);
        },
        "K"_a, "V"_a, doc("set_key"));
    c.def(
        "set_key",
        [](GeotiffFile& self, int K, double V) {
          self.set_key(static_cast<GeotiffFile::geokey_t>(K), V);
        },
        "K"_a, "V"_a, doc("set_key"));
    c.def(
        "set_key",
        [](GeotiffFile& self, int K, const std::string& V) {
          self.set_key(static_cast<GeotiffFile::geokey_t>(K), V);
        },
        "K"_a, "V"_a, doc("set_key"));
    c.def("write_key", &GeotiffFile::write_key, doc("write_key"));
    c.def(
        "has_key",
        [](const GeotiffFile& self, int K) {
          return self.has_key(static_cast<GeotiffFile::geokey_t>(K));
        },
        "K"_a, doc("has_key"));
    c.def(
        "has_tiftag",
        [](const GeotiffFile& self, int K) {
          return self.has_tiftag(static_cast<GeotiffFile::tiftag_t>(K));
        },
        "K"_a, doc("has_tiftag"));
    c.def_static(
        "key_name",
        [](int K) {
          return GeotiffFile::key_name(static_cast<GeotiffFile::geokey_t>(K));
        },
        "K"_a, doc("key_name"));
    c.def_static(
        "key_name_uppercase",
        [](int K) {
          return GeotiffFile::key_name_uppercase(
              static_cast<GeotiffFile::geokey_t>(K));
        },
        "K"_a, doc("key_name_uppercase"));
    c.def_static(
        "value_name",
        [](int K, GeotiffFile::geocode_t V) {
          return GeotiffFile::value_name(static_cast<GeotiffFile::geokey_t>(K),
                                         V);
        },
        "K"_a, "V"_a, doc("value_name"));
    c.def_static(
        "key_type",
        [](int K) {
          return static_cast<int>(
              GeotiffFile::key_type(static_cast<GeotiffFile::geokey_t>(K)));
        },
        "K"_a, doc("key_type"));
    // The key lists, as lists of int.
    const auto key_list = [](const std::vector<GeotiffFile::geokey_t>& V) {
      return std::vector<int>(V.begin(), V.end());
    };
    c.def_static(
        "geotiff_tag_ascii",
        [key_list]() { return key_list(GeotiffFile::geotiff_tag_ascii()); },
        doc("geotiff_tag_ascii"));
    c.def_static(
        "geotiff_tag_double",
        [key_list]() { return key_list(GeotiffFile::geotiff_tag_double()); },
        doc("geotiff_tag_double"));
    c.def_static(
        "geotiff_tag_short",
        [key_list]() { return key_list(GeotiffFile::geotiff_tag_short()); },
        doc("geotiff_tag_short"));
    c.def("write_1x1_file", &GeotiffFile::write_1x1_file,
          doc("write_1x1_file"));
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(&GeotiffFile::file_name, nb::const_),
                  doc("file_name"));
    c.def_prop_ro("resolved_file_name", &GeotiffFile::resolved_file_name,
                  doc("resolved_file_name"));
    c.def_prop_ro("mode", nb::overload_cast<>(&GeotiffFile::mode, nb::const_),
                  doc("mode"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<GeotiffFile>();
  }
}
