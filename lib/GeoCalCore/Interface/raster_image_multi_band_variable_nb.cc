// Python bindings for raster_image_multi_band_variable.h, image_ground_connection.h (converted from raster_image_multi_band_variable.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "raster_image_multi_band_variable.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_raster_image_multi_band_variable(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::RasterImageMultiBandVariable");
    nb::class_<RasterImageMultiBandVariable, RasterImageMultiBand> c(
        m, "RasterImageMultiBandVariable", doc());
    c.def(nb::new_(
        []() { return std::make_shared<RasterImageMultiBandVariable>(); }));
    c.def(
        nb::new_(
            [](const std::vector<std::shared_ptr<RasterImage>>& Raster_image) {
              return std::make_shared<RasterImageMultiBandVariable>(
                  Raster_image);
            }),
        "Raster_image"_a);
    c.def("add_raster_image", &RasterImageMultiBandVariable::add_raster_image,
          "Ri"_a, doc("add_raster_image"));
    c.def("raster_image", &RasterImageMultiBandVariable::raster_image_ptr,
          "band"_a, doc("raster_image_ptr"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RasterImageMultiBandVariable>();
  }
}
