// Python bindings for constant_raster_image.h, image_ground_connection.h (converted from constant_raster_image.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "constant_raster_image.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_constant_raster_image(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ConstantRasterImage");
    nb::class_<ConstantRasterImage, RasterImageVariable> c(
        m, "ConstantRasterImage", doc());
    c.def(nb::new_([](int Number_line, int Number_sample, int Value) {
            return std::make_shared<ConstantRasterImage>(Number_line,
                                                         Number_sample, Value);
          }),
          "Number_line"_a, "Number_sample"_a, "Value"_a);
    c.def(nb::new_([](const MapInfo& Mi, int Value) {
            return std::make_shared<ConstantRasterImage>(Mi, Value);
          }),
          "Mi"_a, "Value"_a);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ConstantRasterImage>();
  }
}
