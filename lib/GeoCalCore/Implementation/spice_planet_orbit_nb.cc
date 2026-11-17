// Python bindings for spice_planet_orbit.h (converted from spice_planet_orbit.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "spice_planet_orbit.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_spice_planet_orbit(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SpicePlanetOrbit");
    nb::class_<SpicePlanetOrbit, Orbit> c(m, "SpicePlanetOrbit", doc());
    c.def(nb::new_([](const std::string& Target_name,
                      const std::string& Spacecraft_reference_frame_name,
                      int Naif_id, const std::string& Abcorr) {
            return std::make_shared<SpicePlanetOrbit>(
                Target_name, Spacecraft_reference_frame_name, Naif_id, Abcorr);
          }),
          "Target_name"_a, "Spacecraft_reference_frame_name"_a, "Naif_id"_a,
          "Abcorr"_a = "NONE");
    c.def(nb::new_([](const std::string& Target_name,
                      const std::string& Spacecraft_reference_frame_name,
                      const std::vector<std::string>& Kernel_list, int Naif_id,
                      const std::string& Abcorr) {
            return std::make_shared<SpicePlanetOrbit>(
                Target_name, Spacecraft_reference_frame_name, Kernel_list,
                Naif_id, Abcorr);
          }),
          "Target_name"_a, "Spacecraft_reference_frame_name"_a, "Kernel_list"_a,
          "Naif_id"_a, "Abcorr"_a = "NONE");
    c.def(nb::new_([](const std::string& Target_name,
                      const std::string& Spacecraft_reference_frame_name,
                      const SpiceKernelList& Kernel_list, int Naif_id,
                      const std::string& Abcorr) {
            return std::make_shared<SpicePlanetOrbit>(
                Target_name, Spacecraft_reference_frame_name, Kernel_list,
                Naif_id, Abcorr);
          }),
          "Target_name"_a, "Spacecraft_reference_frame_name"_a, "Kernel_list"_a,
          "Naif_id"_a, "Abcorr"_a = "NONE");
    c.def("orbit_data",
          nb::overload_cast<Time>(&SpicePlanetOrbit::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def("orbit_data",
          nb::overload_cast<const TimeWithDerivative&>(
              &SpicePlanetOrbit::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def("set_min_time", &SpicePlanetOrbit::set_min_time, "Tmin"_a,
          doc("set_min_time"));
    c.def("set_max_time", &SpicePlanetOrbit::set_max_time, "Tmax"_a,
          doc("set_max_time"));
    c.def(
        "surface_intersect",
        [](const SpicePlanetOrbit& self, const Time& T, const ScLookVector& Slv,
           const std::string& Corr_type, const std::string& Method) {
          std::shared_ptr<GroundCoordinate> out0{};
          double out1{};
          self.surface_intersect(T, Slv, out0, out1, Corr_type, Method);
          return nb::make_tuple(out0, out1);
        },
        "T"_a, "Slv"_a, "Corr_type"_a = "CN+S", "Method"_a = "Ellipsoid",
        doc("surface_intersect"));
    c.def_prop_ro(
        "kernel_list",
        nb::overload_cast<>(&SpicePlanetOrbit::kernel_list, nb::const_),
        doc("kernel_list"));
    c.def_prop_ro("naif_id",
                  nb::overload_cast<>(&SpicePlanetOrbit::naif_id, nb::const_),
                  doc("naif_id"));
    c.def_prop_ro(
        "target_name",
        nb::overload_cast<>(&SpicePlanetOrbit::target_name, nb::const_),
        doc("target_name"));
    c.def_prop_ro(
        "spacecraft_reference_frame_name",
        nb::overload_cast<>(&SpicePlanetOrbit::spacecraft_reference_frame_name,
                            nb::const_),
        doc("spacecraft_reference_frame_name"));
    c.def_prop_rw(
        "aberration_correction",
        nb::overload_cast<>(&SpicePlanetOrbit::aberration_correction,
                            nb::const_),
        [](SpicePlanetOrbit& self, const std::string& v) {
          self.aberration_correction(v);
        },
        doc("aberration_correction"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SpicePlanetOrbit>();
  }
}
