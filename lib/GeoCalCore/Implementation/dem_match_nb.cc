// Python bindings for dem_match.h (converted from dem_match.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "dem_match.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_dem_match(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::DemMatch");
    nb::class_<DemMatch> c(m, "DemMatch", doc(), nb::dynamic_attr(),
                           nb::is_weak_referenceable());
    c.def(nb::new_([](const std::shared_ptr<ImageToImageMatch>& Match,
                      const std::shared_ptr<RayIntersect>& Ray_intersect,
                      double Max_dist_good_point) {
            return std::make_shared<DemMatch>(Match, Ray_intersect,
                                              Max_dist_good_point);
          }),
          "Match"_a, "Ray_intersect"_a, "Max_dist_good_point"_a);
    c.def("surface_point",
          nb::overload_cast<int, int, int, int, int, int, bool>(
              &DemMatch::surface_point, nb::const_),
          "Lstart"_a, "Sstart"_a, "Lend"_a, "Send"_a, "Lstride"_a = 1,
          "Sstride"_a = 1, "Include_ic"_a = false, doc("surface_point"));
    c.def("surface_point",
          nb::overload_cast<const MapInfo&, bool>(&DemMatch::surface_point,
                                                  nb::const_),
          "Mi"_a, "Include_ic"_a = false, doc("surface_point"));
    c.def_prop_ro("match", nb::overload_cast<>(&DemMatch::match, nb::const_),
                  doc("match"));
    c.def_prop_ro("ray_intersect",
                  nb::overload_cast<>(&DemMatch::ray_intersect, nb::const_),
                  doc("ray_intersect"));
    c.def_prop_ro("max_distance",
                  nb::overload_cast<>(&DemMatch::max_distance, nb::const_),
                  doc("max_distance"));
    c.def_prop_ro("number_point",
                  nb::overload_cast<>(&DemMatch::number_point, nb::const_),
                  doc("number_point"));
    c.def_prop_ro("number_match",
                  nb::overload_cast<>(&DemMatch::number_match, nb::const_),
                  doc("number_match"));
    c.def_prop_ro("number_success",
                  nb::overload_cast<>(&DemMatch::number_success, nb::const_),
                  doc("number_success"));
    c.def_prop_ro("diagnostic",
                  nb::overload_cast<>(&DemMatch::diagnostic, nb::const_),
                  doc("diagnostic"));
    c.def_prop_ro("all_distance_stat",
                  nb::overload_cast<>(&DemMatch::all_distance_stat, nb::const_),
                  doc("all_distance_stat"));
    c.def_prop_ro(
        "good_distance_stat",
        nb::overload_cast<>(&DemMatch::good_distance_stat, nb::const_),
        doc("good_distance_stat"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_init(
        c, 1, {"match", "ray_intersect", "max_distance"});
    cxx_python_rules_nb::register_type<DemMatch>();
  }
}
