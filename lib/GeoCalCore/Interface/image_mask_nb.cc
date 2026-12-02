// Python bindings for image_mask.h (converted from image_mask.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "image_mask.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_image_mask(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ImageMask");
    nb::class_<ImageMask> c(m, "ImageMask", doc(), nb::dynamic_attr(),
                            nb::is_weak_referenceable());
    c.def("mask", &ImageMask::mask, "Line"_a, "Sample"_a, doc("mask"));
    c.def("mask_ic", &ImageMask::mask_ic, "Ic"_a, doc("mask_ic"));
    c.def("area_any_masked", &ImageMask::area_any_masked, "Line"_a, "Sample"_a,
          "Number_line"_a, "Number_sample"_a, doc("area_any_masked"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ImageMask>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::OffsetImageMask");
    nb::class_<OffsetImageMask, ImageMask> c(m, "OffsetImageMask", doc());
    c.def(nb::new_([](const std::shared_ptr<ImageMask>& Im_original,
                      double Line_offset, double Sample_offset) {
            return std::make_shared<OffsetImageMask>(Im_original, Line_offset,
                                                     Sample_offset);
          }),
          "Im_original"_a, "Line_offset"_a, "Sample_offset"_a);
    c.def_prop_ro(
        "original_image_mask",
        nb::overload_cast<>(&OffsetImageMask::original_image_mask, nb::const_),
        doc("original_image_mask"));
    c.def_prop_ro(
        "line_offset",
        nb::overload_cast<>(&OffsetImageMask::line_offset, nb::const_),
        doc("line_offset"));
    c.def_prop_ro(
        "sample_offset",
        nb::overload_cast<>(&OffsetImageMask::sample_offset, nb::const_),
        doc("sample_offset"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<OffsetImageMask>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::CombinedImageMask");
    nb::class_<CombinedImageMask, ImageMask> c(m, "CombinedImageMask", doc());
    c.def(nb::new_([]() { return std::make_shared<CombinedImageMask>(); }));
    c.def(nb::new_([](const std::vector<std::shared_ptr<ImageMask>>& Ml) {
            return std::make_shared<CombinedImageMask>(Ml);
          }),
          "Ml"_a);
    c.def("mask", &CombinedImageMask::mask, "Line"_a, "Sample"_a, doc("mask"));
    c.def_rw("mask_list", &CombinedImageMask::mask_list);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CombinedImageMask>();
  }
  {
    auto c = cxx_python_rules_nb::unhashable(
        nb::bind_vector<std::vector<std::shared_ptr<ImageMask>>>(
            m, "Vector_ImageMask", nb::dynamic_attr(),
            nb::is_weak_referenceable()));
    cxx_python_rules_nb::pickle_vector(c);
  }
}
