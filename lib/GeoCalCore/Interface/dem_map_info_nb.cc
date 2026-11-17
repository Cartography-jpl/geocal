// Python bindings for dem_map_info.h (converted from dem_map_info.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "dem_map_info.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_dem_map_info(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::DemMapInfo");
    nb::class_<DemMapInfo, Dem> c(m, "DemMapInfo", doc());
    c.def("change_to_geodetic360", &DemMapInfo::change_to_geodetic360,
          doc("change_to_geodetic360"));
    c.def("change_to_geodetic", &DemMapInfo::change_to_geodetic,
          doc("change_to_geodetic"));
    c.def("distance_to_surface", &DemMapInfo::distance_to_surface, "Gp"_a,
          doc("distance_to_surface"));
    c.def("height_datum",
          nb::overload_cast<const GroundCoordinate&>(&DemMapInfo::height_datum,
                                                     nb::const_),
          "Gp"_a, doc("height_datum"));
    c.def("height_reference_surface",
          nb::overload_cast<const GroundCoordinate&>(
              &DemMapInfo::height_reference_surface, nb::const_),
          "Gp"_a, doc("height_reference_surface"));
    c.def(
        "gradient",
        [](const DemMapInfo& self, int Y_index, int X_index) {
          double out0{};
          double out1{};
          self.gradient(Y_index, X_index, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Y_index"_a, "X_index"_a, doc("gradient"));
    c.def("slope_riserun",
          nb::overload_cast<int, int>(&DemMapInfo::slope_riserun, nb::const_),
          "Y_index"_a, "X_index"_a, doc("slope_riserun"));
    c.def("slope_percentage", &DemMapInfo::slope_percentage, "Y_index"_a,
          "X_index"_a, doc("slope_percentage"));
    c.def("slope_radian",
          nb::overload_cast<int, int>(&DemMapInfo::slope_radian, nb::const_),
          "Y_index"_a, "X_index"_a, doc("slope_radian"));
    c.def("slope_degree", &DemMapInfo::slope_degree, "Y_index"_a, "X_index"_a,
          doc("slope_degree"));
    c.def("aspect", &DemMapInfo::aspect, "Y_index"_a, "X_index"_a,
          doc("aspect"));
    c.def(
        "slope_and_aspect",
        [](const DemMapInfo& self, const GroundCoordinate& Gc) {
          double out0{};
          double out1{};
          self.slope_and_aspect(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("slope_and_aspect"));
    c.def(
        "slope_and_aspect_nearest_neighbor",
        [](const DemMapInfo& self, const GroundCoordinate& Gc) {
          double out0{};
          double out1{};
          self.slope_and_aspect_nearest_neighbor(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("slope_and_aspect_nearest_neighbor"));
    c.def("surface_point", &DemMapInfo::surface_point, "Gp"_a,
          doc("surface_point"));
    c.def_prop_ro("is_geodetic_360",
                  nb::overload_cast<>(&DemMapInfo::is_geodetic_360, nb::const_),
                  doc("is_geodetic_360"));
    c.def_prop_ro("datum",
                  nb::overload_cast<>(&DemMapInfo::datum_ptr, nb::const_),
                  doc("datum_ptr"));
    c.def_prop_ro("map_info",
                  nb::overload_cast<>(&DemMapInfo::map_info, nb::const_),
                  doc("map_info"));
    c.def_prop_ro(
        "outside_dem_is_error",
        nb::overload_cast<>(&DemMapInfo::outside_dem_is_error, nb::const_),
        doc("outside_dem_is_error"));
    c.def_prop_ro("naif_code",
                  nb::overload_cast<>(&DemMapInfo::naif_code, nb::const_),
                  doc("naif_code"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<DemMapInfo>();
  }
}
