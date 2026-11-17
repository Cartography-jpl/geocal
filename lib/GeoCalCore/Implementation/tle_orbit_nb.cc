// Python bindings for tle_orbit.h (converted from tle_orbit.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "tle_orbit.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_tle_orbit(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::TleOrbit");
    nb::class_<TleOrbit, Orbit> c(m, "TleOrbit", doc());
    c.def(nb::new_([](const std::string& Tle) {
            return std::make_shared<TleOrbit>(Tle);
          }),
          "Tle"_a);
    c.def("orbit_data",
          nb::overload_cast<Time>(&TleOrbit::orbit_data, nb::const_), "T"_a,
          doc("orbit_data"));
    c.def("orbit_data",
          nb::overload_cast<const TimeWithDerivative&>(&TleOrbit::orbit_data,
                                                       nb::const_),
          "T"_a, doc("orbit_data"));
    c.def_prop_ro("tle", nb::overload_cast<>(&TleOrbit::tle, nb::const_),
                  doc("tle"));
    c.def_prop_ro("epoch", nb::overload_cast<>(&TleOrbit::epoch, nb::const_),
                  doc("epoch"));
    c.def_prop_ro(
        "revolution_number_at_epoch",
        nb::overload_cast<>(&TleOrbit::revolution_number_at_epoch, nb::const_),
        doc("revolution_number_at_epoch"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<TleOrbit>();
  }
}
