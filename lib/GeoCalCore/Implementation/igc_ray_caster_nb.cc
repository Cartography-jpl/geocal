// Python bindings for igc_ray_caster.h (converted from igc_ray_caster.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "igc_ray_caster.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_igc_ray_caster(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::IgcRayCaster");
    nb::class_<IgcRayCaster, RayCaster> c(m, "IgcRayCaster", doc());
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc,
                      int Number_line_framelet, int Start_line, int Number_line,
                      int Number_integration_step, double Resolution,
                      double Max_height, int Start_sample, int Number_sample,
                      bool Include_path_distance,
                      double Intersection_resolution) {
            return std::make_shared<IgcRayCaster>(
                Igc, Number_line_framelet, Start_line, Number_line,
                Number_integration_step, Resolution, Max_height, Start_sample,
                Number_sample, Include_path_distance, Intersection_resolution);
          }),
          "Igc"_a, "Number_line_framelet"_a = 1, "Start_line"_a = 0,
          "Number_line"_a = -1, "Number_integration_step"_a = 2,
          "Resolution"_a = 100, "Max_height"_a = 10e3, "Start_sample"_a = 0,
          "Number_sample"_a = -1, "Include_path_distance"_a = false,
          "Intersection_resolution"_a = -1);
    c.def("next_position", &IgcRayCaster::next_position, doc("next_position"));
    c.def_prop_rw(
        "number_sub_line",
        nb::overload_cast<>(&IgcRayCaster::number_sub_line, nb::const_),
        [](IgcRayCaster& self, const int& v) { self.number_sub_line(v); },
        doc("number_sub_line"));
    c.def_prop_rw(
        "number_sub_sample",
        nb::overload_cast<>(&IgcRayCaster::number_sub_sample, nb::const_),
        [](IgcRayCaster& self, const int& v) { self.number_sub_sample(v); },
        doc("number_sub_sample"));
    c.def_prop_rw(
        "number_integration_step",
        nb::overload_cast<>(&IgcRayCaster::number_integration_step, nb::const_),
        [](IgcRayCaster& self, const int& v) {
          self.number_integration_step(v);
        },
        doc("number_integration_step"));
    c.def_prop_rw(
        "include_path_distance",
        nb::overload_cast<>(&IgcRayCaster::include_path_distance, nb::const_),
        [](IgcRayCaster& self, const bool& v) {
          self.include_path_distance(v);
        },
        doc("include_path_distance"));
    c.def_prop_ro(
        "number_line_framelet",
        nb::overload_cast<>(&IgcRayCaster::number_line_framelet, nb::const_),
        doc("number_line_framelet"));
    c.def_prop_ro("start_sample",
                  nb::overload_cast<>(&IgcRayCaster::start_sample, nb::const_),
                  doc("start_sample"));
    c.def_prop_ro("number_sample",
                  nb::overload_cast<>(&IgcRayCaster::number_sample, nb::const_),
                  doc("number_sample"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<IgcRayCaster>();
  }
}
