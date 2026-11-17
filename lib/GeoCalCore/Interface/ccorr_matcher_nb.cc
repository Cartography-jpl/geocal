// Python bindings for ccorr_matcher.h, image_ground_connection.h (converted from ccorr_matcher.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "ccorr_matcher.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_ccorr_matcher(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::CcorrMatcher");
    nb::class_<CcorrMatcher, ImageMatcher> c(m, "CcorrMatcher", doc());
    c.def(
        nb::new_([](int Target_nline, int Target_nsamp, int Template_nline,
                    int Template_nsamp, double Min_ccorr, double Min_variance) {
          return std::make_shared<CcorrMatcher>(Target_nline, Target_nsamp,
                                                Template_nline, Template_nsamp,
                                                Min_ccorr, Min_variance);
        }),
        "Target_nline"_a = 37, "Target_nsamp"_a = 37, "Template_nline"_a = 9,
        "Template_nsamp"_a = 9, "Min_ccorr"_a = 0.3, "Min_variance"_a = 0);
    c.def(
        "match_mask",
        [](const CcorrMatcher& self, const RasterImage& Ref,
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
        "min_correlation",
        nb::overload_cast<>(&CcorrMatcher::min_correlation, nb::const_),
        doc("min_correlation"));
    c.def_prop_ro("min_variance",
                  nb::overload_cast<>(&CcorrMatcher::min_variance, nb::const_),
                  doc("min_variance"));
    c.def_prop_ro(
        "target_number_line",
        nb::overload_cast<>(&CcorrMatcher::target_number_line, nb::const_),
        doc("target_number_line"));
    c.def_prop_ro(
        "target_number_sample",
        nb::overload_cast<>(&CcorrMatcher::target_number_sample, nb::const_),
        doc("target_number_sample"));
    c.def_prop_ro(
        "template_number_line",
        nb::overload_cast<>(&CcorrMatcher::template_number_line, nb::const_),
        doc("template_number_line"));
    c.def_prop_ro(
        "template_number_sample",
        nb::overload_cast<>(&CcorrMatcher::template_number_sample, nb::const_),
        doc("template_number_sample"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CcorrMatcher>();
  }
}
