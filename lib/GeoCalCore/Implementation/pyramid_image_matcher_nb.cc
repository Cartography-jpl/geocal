// Python bindings for pyramid_image_matcher.h, image_ground_connection.h (converted from pyramid_image_matcher.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "pyramid_image_matcher.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_pyramid_image_matcher(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::PyramidImageMatcher");
    nb::class_<PyramidImageMatcher, ImageMatcher> c(m, "PyramidImageMatcher",
                                                    doc());
    c.def(nb::new_([](const std::shared_ptr<ImageMatcher>& Im, int start_level,
                      bool Only_accept_finest_resolution) {
            return std::make_shared<PyramidImageMatcher>(
                Im, start_level, Only_accept_finest_resolution);
          }),
          "Im"_a, "start_level"_a, "Only_accept_finest_resolution"_a = false);
    c.def(
        "match_mask",
        [](const PyramidImageMatcher& self, const RasterImage& Ref,
           const ImageMask& Ref_mask, const RasterImage& New,
           const ImageMask& New_mask, const ImageCoordinate& Ref_loc,
           const ImageCoordinate& New_guess) {
          ImageCoordinate out0{};
          double out1{};
          double out2{};
          bool out3{};
          int* out4{};
          self.match_mask(Ref, Ref_mask, New, New_mask, Ref_loc, New_guess,
                          out0, out1, out2, out3, out4);
          return nb::make_tuple(out0, out1, out2, out3, out4);
        },
        "Ref"_a, "Ref_mask"_a, "New"_a, "New_mask"_a, "Ref_loc"_a,
        "New_guess"_a, doc("match_mask"));
    c.def_prop_ro(
        "start_level",
        nb::overload_cast<>(&PyramidImageMatcher::start_level, nb::const_),
        doc("start_level"));
    c.def_prop_ro(
        "only_accept_finest_resolution",
        nb::overload_cast<>(&PyramidImageMatcher::only_accept_finest_resolution,
                            nb::const_),
        doc("only_accept_finest_resolution"));
    c.def_prop_ro("underlying_matcher",
                  nb::overload_cast<>(&PyramidImageMatcher::underlying_matcher,
                                      nb::const_),
                  doc("underlying_matcher"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<PyramidImageMatcher>();
  }
}
