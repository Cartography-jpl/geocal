// Python bindings for ground_mask_image.h, image_ground_connection.h (converted from ground_mask_image.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "ground_mask_image.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_ground_mask_image(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GroundMaskImage");
    nb::class_<GroundMaskImage, GroundMask> c(m, "GroundMaskImage", doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Img, int Mask_value,
                      bool Outside_is_masked) {
            return std::make_shared<GroundMaskImage>(Img, Mask_value,
                                                     Outside_is_masked);
          }),
          "Img"_a, "Mask_value"_a = 0, "Outside_is_masked"_a = false);
    c.def("mask", &GroundMaskImage::mask, "Gc"_a, doc("mask"));
    c.def("region_masked", &GroundMaskImage::region_masked, "Ulc"_a, "Lrc"_a,
          doc("region_masked"));
    c.def_prop_ro(
        "raster_image",
        nb::overload_cast<>(&GroundMaskImage::raster_image_ptr, nb::const_),
        doc("raster_image_ptr"));
    c.def_prop_ro(
        "masked_value",
        nb::overload_cast<>(&GroundMaskImage::masked_value, nb::const_),
        doc("masked_value"));
    c.def_prop_ro(
        "outside_is_masked",
        nb::overload_cast<>(&GroundMaskImage::outside_is_masked, nb::const_),
        doc("outside_is_masked"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<GroundMaskImage>();
  }
}
