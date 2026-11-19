// Python bindings for image_matcher.h, image_ground_connection.h (converted from image_matcher.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "image_matcher.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_image_matcher(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ImageMatcher");
    nb::class_<ImageMatcher> c(m, "ImageMatcher", doc(), nb::dynamic_attr(),
                               nb::is_weak_referenceable());
    c.def(
        "match",
        [](const ImageMatcher& self, const RasterImage& Ref,
           const RasterImage& New, const ImageCoordinate& Ref_loc,
           const ImageCoordinate& New_guess) {
          ImageCoordinate out0{};
          double out1{};
          double out2{};
          bool out3{};
          int out4{};
          self.match(Ref, New, Ref_loc, New_guess, out0, out1, out2, out3,
                     &out4);
          return nb::make_tuple(out0, out1, out2, out3, out4);
        },
        "Ref"_a, "New"_a, "Ref_loc"_a, "New_guess"_a, doc("match"));
    c.def(
        "match_mask",
        [](const ImageMatcher& self, const RasterImage& Ref,
           const ImageMask& Ref_mask, const RasterImage& New,
           const ImageMask& New_mask, const ImageCoordinate& Ref_loc,
           const ImageCoordinate& New_guess) {
          ImageCoordinate out0{};
          double out1{};
          double out2{};
          bool out3{};
          int out4{};
          self.match_mask(Ref, Ref_mask, New, New_mask, Ref_loc, New_guess,
                          out0, out1, out2, out3, &out4);
          return nb::make_tuple(out0, out1, out2, out3, out4);
        },
        "Ref"_a, "Ref_mask"_a, "New"_a, "New_mask"_a, "Ref_loc"_a,
        "New_guess"_a, doc("match_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ImageMatcher>();
  }
}
