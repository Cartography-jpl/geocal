// Python bindings for ccorr_lsm_matcher.h, image_ground_connection.h (converted from ccorr_lsm_matcher.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "ccorr_lsm_matcher.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_ccorr_lsm_matcher(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::CcorrLsmMatcher");
    nb::class_<CcorrLsmMatcher, ImageMatcher> c(m, "CcorrLsmMatcher", doc());
    c.def(nb::new_([](bool Accept_ccorr_only) {
            return std::make_shared<CcorrLsmMatcher>(Accept_ccorr_only);
          }),
          "Accept_ccorr_only"_a = false);
    c.def(nb::new_([](const std::shared_ptr<ImageMatcher>& Ccorr,
                      const std::shared_ptr<ImageMatcher>& LsmMatcher,
                      bool Accept_ccorr_only) {
            return std::make_shared<CcorrLsmMatcher>(Ccorr, LsmMatcher,
                                                     Accept_ccorr_only);
          }),
          "Ccorr"_a, "LsmMatcher"_a, "Accept_ccorr_only"_a = false);
    c.def(
        "match_mask",
        [](const CcorrLsmMatcher& self, const RasterImage& Ref,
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
    c.def_prop_ro(
        "ccorr_matcher",
        nb::overload_cast<>(&CcorrLsmMatcher::ccorr_matcher_ptr, nb::const_),
        doc("ccorr_matcher_ptr"));
    c.def_prop_ro(
        "lsm_matcher",
        nb::overload_cast<>(&CcorrLsmMatcher::lsm_matcher_ptr, nb::const_),
        doc("lsm_matcher_ptr"));
    c.def_prop_ro(
        "accept_ccorr_only",
        nb::overload_cast<>(&CcorrLsmMatcher::accept_ccorr_only, nb::const_),
        doc("accept_ccorr_only"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CcorrLsmMatcher>();
  }
}
