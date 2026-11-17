// Python bindings for lsm_matcher.h, image_ground_connection.h (converted from lsm_matcher.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "lsm_matcher.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_lsm_matcher(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::LsmMatcher");
    nb::class_<LsmMatcher, ImageMatcher> c(m, "LsmMatcher", doc());
    c.def(nb::new_([](int Number_line, int Number_sample, int Border_size,
                      double Precision_goal, double Precision_requirement,
                      double Max_sigma, double Rad_uncertainty_factor,
                      double Precision_min_geo_goal,
                      double Precision_min_rad_goal) {
            return std::make_shared<LsmMatcher>(
                Number_line, Number_sample, Border_size, Precision_goal,
                Precision_requirement, Max_sigma, Rad_uncertainty_factor,
                Precision_min_geo_goal, Precision_min_rad_goal);
          }),
          "Number_line"_a = 21, "Number_sample"_a = 21, "Border_size"_a = 3,
          "Precision_goal"_a = 0.0625, "Precision_requirement"_a = 0.2,
          "Max_sigma"_a = 0.5, "Rad_uncertainty_factor"_a = 2.0,
          "Precision_min_geo_goal"_a = 0.15, "Precision_min_rad_goal"_a = 1);
    c.def(
        "match_mask",
        [](const LsmMatcher& self, const RasterImage& Ref,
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
    c.def_prop_ro("number_line",
                  nb::overload_cast<>(&LsmMatcher::number_line, nb::const_),
                  doc("number_line"));
    c.def_prop_ro("number_sample",
                  nb::overload_cast<>(&LsmMatcher::number_sample, nb::const_),
                  doc("number_sample"));
    c.def_prop_ro("border_size",
                  nb::overload_cast<>(&LsmMatcher::border_size, nb::const_),
                  doc("border_size"));
    c.def_prop_ro("precision_goal",
                  nb::overload_cast<>(&LsmMatcher::precision_goal, nb::const_),
                  doc("precision_goal"));
    c.def_prop_ro(
        "precision_requirement",
        nb::overload_cast<>(&LsmMatcher::precision_requirement, nb::const_),
        doc("precision_requirement"));
    c.def_prop_ro("max_sigma",
                  nb::overload_cast<>(&LsmMatcher::max_sigma, nb::const_),
                  doc("max_sigma"));
    c.def_prop_ro(
        "rad_uncertainty_factor",
        nb::overload_cast<>(&LsmMatcher::rad_uncertainty_factor, nb::const_),
        doc("rad_uncertainty_factor"));
    c.def_prop_ro(
        "precision_min_geo_goal",
        nb::overload_cast<>(&LsmMatcher::precision_min_geo_goal, nb::const_),
        doc("precision_min_geo_goal"));
    c.def_prop_ro(
        "precision_min_rad_goal",
        nb::overload_cast<>(&LsmMatcher::precision_min_rad_goal, nb::const_),
        doc("precision_min_rad_goal"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<LsmMatcher>();
  }
}
