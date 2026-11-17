// Python bindings for phase_correlation_matcher.h, image_ground_connection.h (converted from phase_correlation_matcher.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "phase_correlation_matcher.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_phase_correlation_matcher(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::PhaseCorrelationMatcher");
    nb::class_<PhaseCorrelationMatcher, ImageMatcher> c(
        m, "PhaseCorrelationMatcher", doc());
    c.def(nb::new_([](int Template_size, int Search_size) {
            return std::make_shared<PhaseCorrelationMatcher>(Template_size,
                                                             Search_size);
          }),
          "Template_size"_a = 32, "Search_size"_a = 32);
    c.def(
        "match_mask",
        [](const PhaseCorrelationMatcher& self, const RasterImage& Ref,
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
    c.def_prop_ro("template_size",
                  nb::overload_cast<>(&PhaseCorrelationMatcher::template_size,
                                      nb::const_),
                  doc("template_size"));
    c.def_prop_ro(
        "search_size",
        nb::overload_cast<>(&PhaseCorrelationMatcher::search_size, nb::const_),
        doc("search_size"));
    c.def_prop_ro(
        "correlation_last_match",
        nb::overload_cast<>(&PhaseCorrelationMatcher::correlation_last_match,
                            nb::const_),
        doc("correlation_last_match"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<PhaseCorrelationMatcher>();
  }
}
