// Python bindings for image_mask_image.h, image_ground_connection.h (converted from image_mask_image.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "image_mask_image.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_image_mask_image(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ImageMaskImage");
    nb::class_<ImageMaskImage, ImageMask> c(m, "ImageMaskImage", doc());
    nb::enum_<ImageMaskImage::OutsideHandling>(c, "OutsideHandling",
                                               nb::is_arithmetic())
        .value("OUTSIDE_MASKED", ImageMaskImage::OUTSIDE_MASKED)
        .value("OUTSIDE_NOT_MASKED", ImageMaskImage::OUTSIDE_NOT_MASKED)
        .value("OUTSIDE_ERROR", ImageMaskImage::OUTSIDE_ERROR)
        .export_values();
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Img, int Mask_value,
                      ImageMaskImage::OutsideHandling Handling) {
            return std::make_shared<ImageMaskImage>(Img, Mask_value, Handling);
          }),
          "Img"_a, "Mask_value"_a = 0,
          "Handling"_a = ImageMaskImage::OUTSIDE_MASKED);
    c.def("mask", &ImageMaskImage::mask, "Line"_a, "Sample"_a, doc("mask"));
    c.def(
        "unmasked_bounding_box",
        [](const ImageMaskImage& self) {
          int out0{};
          int out1{};
          int out2{};
          int out3{};
          self.unmasked_bounding_box(out0, out1, out2, out3);
          return nb::make_tuple(out0, out1, out2, out3);
        },
        doc("unmasked_bounding_box"));
    c.def_prop_ro(
        "raster_image",
        nb::overload_cast<>(&ImageMaskImage::raster_image_ptr, nb::const_),
        doc("raster_image_ptr"));
    c.def_prop_ro(
        "masked_value",
        nb::overload_cast<>(&ImageMaskImage::masked_value, nb::const_),
        doc("masked_value"));
    c.def_prop_ro(
        "outside_handling",
        nb::overload_cast<>(&ImageMaskImage::outside_handling, nb::const_),
        doc("outside_handling"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_init(
        c, 2, {"raster_image", "masked_value", "outside_handling"});
    cxx_python_rules_nb::register_type<ImageMaskImage>();
  }
}
