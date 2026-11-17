// Python bindings for context_sqrt_decode_image.h, image_ground_connection.h (converted from context_sqrt_decode_image.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "context_sqrt_decode_image.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_context_sqrt_decode_image(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::ContextSqrtDecodeImage");
    nb::class_<ContextSqrtDecodeImage, CalcRaster> c(
        m, "ContextSqrtDecodeImage", doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Raw_data) {
            return std::make_shared<ContextSqrtDecodeImage>(Raw_data);
          }),
          "Raw_data"_a);
    c.def_prop_ro(
        "raw_data",
        nb::overload_cast<>(&ContextSqrtDecodeImage::raw_data, nb::const_),
        doc("raw_data"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ContextSqrtDecodeImage>();
  }
}
