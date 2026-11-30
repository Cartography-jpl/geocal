// Python bindings for geocal_gdal.h, ecr.h, image_ground_connection.h (converted from geocal_gdal.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_gdal.h"
#include <nanobind/stl/optional.h>
#include "ecr.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// Not converted, not needed: a #define for SWIG (7x)
void init_geocal_gdal(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GdalBase");
    nb::class_<GdalBase> c(m, "GdalBase", doc(), nb::dynamic_attr(),
                           nb::is_weak_referenceable());
    // SWIG's implicit default constructor (the .i declares none).
    c.def(nb::new_([]() { return std::make_shared<GdalBase>(); }));
    c.def("close", &GdalBase::close, doc("close"));
    c.def("flush", &GdalBase::flush, doc("flush"));
    c.def_prop_rw(
        "map_info", nb::overload_cast<>(&GdalBase::map_info, nb::const_),
        [](GdalBase& self, const MapInfo& v) { self.map_info(v); },
        doc("map_info"));
    // No raster_band: it is a raw GDAL object (GDALRasterBand), which has
    // no python type (as OgrWrapper's GDAL objects, intended changes §1).
    c.def_prop_ro("linear_unit_name",
                  nb::overload_cast<>(&GdalBase::linear_unit_name, nb::const_),
                  doc("linear_unit_name"));
    c.def_prop_ro("linear_unit_scale",
                  nb::overload_cast<>(&GdalBase::linear_unit_scale, nb::const_),
                  doc("linear_unit_scale"));
    c.def_prop_ro("vertical_linear_unit_scale",
                  &GdalBase::vertical_linear_unit_scale,
                  doc("vertical_linear_unit_scale"));
    c.def_prop_ro("unit_type", &GdalBase::unit_type, doc("unit_type"));
    c.def_prop_ro("is_closed",
                  nb::overload_cast<>(&GdalBase::is_closed, nb::const_),
                  doc("is_closed"));
    c.def_prop_ro("rpc", nb::overload_cast<>(&GdalBase::rpc, nb::const_),
                  doc("rpc"));
    cxx_python_rules_nb::printable(c);
    // The %extend of geocal_gdal.i (a null name is an empty string).
    auto str = [](const char* s) { return std::string(s ? s : ""); };
    c.def_static("driver_count", []() { return GDALGetDriverCount(); });
    c.def_static(
        "driver_short_name",
        [str](int i) { return str(GDALGetDriverShortName(GDALGetDriver(i))); },
        "i"_a);
    c.def_static(
        "driver_long_name",
        [str](int i) { return str(GDALGetDriverLongName(GDALGetDriver(i))); },
        "i"_a);
    c.def_static(
        "driver_help_url",
        [str](int i) { return str(GDALGetDriverHelpTopic(GDALGetDriver(i))); },
        "i"_a);
    c.def_static(
        "driver_option_list",
        [str](int i) {
          return str(GDALGetDriverCreationOptionList(GDALGetDriver(i)));
        },
        "i"_a);
    cxx_python_rules_nb::register_type<GdalBase>();
  }
  m.def("gdal_driver_name", &gdal_driver_name, "Fname"_a,
        cxx_python_rules_nb::doc("GeoCal::gdal_driver_name"));
}
