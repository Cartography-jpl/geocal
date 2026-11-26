// Python bindings for quickbird_orbit.h (converted from quickbird_orbit.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "quickbird_orbit.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_quickbird_orbit(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::QuickBirdEphemeris");
    nb::class_<QuickBirdEphemeris> c(m, "QuickBirdEphemeris", doc(),
                                     nb::dynamic_attr(),
                                     nb::is_weak_referenceable());
    c.def(nb::new_([](const std::string& Fname) {
            return std::make_shared<QuickBirdEphemeris>(Fname);
          }),
          "Fname"_a);
    c.def_prop_ro(
        "min_time",
        nb::overload_cast<>(&QuickBirdEphemeris::min_time, nb::const_),
        doc("min_time"));
    c.def_prop_ro(
        "max_time",
        nb::overload_cast<>(&QuickBirdEphemeris::max_time, nb::const_),
        doc("max_time"));
    c.def_prop_ro(
        "time_spacing",
        nb::overload_cast<>(&QuickBirdEphemeris::time_spacing, nb::const_),
        doc("time_spacing"));
    c.def_prop_ro(
        "ephemeris",
        nb::overload_cast<>(&QuickBirdEphemeris::ephemeris, nb::const_),
        doc("ephemeris"));
    c.def_prop_ro(
        "file_name",
        nb::overload_cast<>(&QuickBirdEphemeris::file_name, nb::const_),
        doc("file_name"));
    c.def_prop_ro("resolved_file_name", &QuickBirdEphemeris::resolved_file_name,
                  doc("resolved_file_name"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<QuickBirdEphemeris>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::QuickBirdAttitude");
    nb::class_<QuickBirdAttitude> c(m, "QuickBirdAttitude", doc(),
                                    nb::dynamic_attr(),
                                    nb::is_weak_referenceable());
    c.def(nb::new_([](const std::string& Fname) {
            return std::make_shared<QuickBirdAttitude>(Fname);
          }),
          "Fname"_a);
    c.def_prop_ro("min_time",
                  nb::overload_cast<>(&QuickBirdAttitude::min_time, nb::const_),
                  doc("min_time"));
    c.def_prop_ro("max_time",
                  nb::overload_cast<>(&QuickBirdAttitude::max_time, nb::const_),
                  doc("max_time"));
    c.def_prop_ro(
        "time_spacing",
        nb::overload_cast<>(&QuickBirdAttitude::time_spacing, nb::const_),
        doc("time_spacing"));
    c.def_prop_ro("attitude",
                  nb::overload_cast<>(&QuickBirdAttitude::attitude, nb::const_),
                  doc("attitude"));
    c.def_prop_ro(
        "file_name",
        nb::overload_cast<>(&QuickBirdAttitude::file_name, nb::const_),
        doc("file_name"));
    c.def_prop_ro("resolved_file_name", &QuickBirdAttitude::resolved_file_name,
                  doc("resolved_file_name"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<QuickBirdAttitude>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::QuickBirdOrbit");
    nb::class_<QuickBirdOrbit, Orbit> c(m, "QuickBirdOrbit", doc());
    c.def(nb::new_([](const std::string& Ephemeris_file,
                      const std::string& Attitude_file) {
            return std::make_shared<QuickBirdOrbit>(Ephemeris_file,
                                                    Attitude_file);
          }),
          "Ephemeris_file"_a, "Attitude_file"_a = "");
    c.def("orbit_data",
          nb::overload_cast<Time>(&QuickBirdOrbit::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def("orbit_data",
          nb::overload_cast<const TimeWithDerivative&>(
              &QuickBirdOrbit::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def_prop_ro(
        "ephemeris_file_name",
        nb::overload_cast<>(&QuickBirdOrbit::ephemeris_file_name, nb::const_),
        doc("ephemeris_file_name"));
    c.def_prop_ro(
        "attitude_file_name",
        nb::overload_cast<>(&QuickBirdOrbit::attitude_file_name, nb::const_),
        doc("attitude_file_name"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<QuickBirdOrbit>();
  }
}
