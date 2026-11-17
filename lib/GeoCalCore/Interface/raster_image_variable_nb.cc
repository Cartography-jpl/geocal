// Python bindings for raster_image_variable.h, image_ground_connection.h (converted from raster_image_variable.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "raster_image_variable.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_raster_image_variable(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RasterImageVariable");
    nb::class_<RasterImageVariable, RasterImage> c(m, "RasterImageVariable",
                                                   doc());
    c.def("change_to_geodetic360", &RasterImageVariable::change_to_geodetic360,
          doc("change_to_geodetic360"));
    c.def("change_to_geodetic", &RasterImageVariable::change_to_geodetic,
          doc("change_to_geodetic"));
    c.def_prop_ro(
        "is_geodetic_360",
        nb::overload_cast<>(&RasterImageVariable::is_geodetic_360, nb::const_),
        doc("is_geodetic_360"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<RasterImageVariable>();
  }
}
