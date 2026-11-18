// Python bindings for spice_kepler_orbit.h (converted from spice_kepler_orbit.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "spice_kepler_orbit.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_spice_kepler_orbit(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SpiceKeplerOrbit");
    nb::class_<SpiceKeplerOrbit, Orbit> c(m, "SpiceKeplerOrbit", doc());
    c.def(nb::new_([](const blitz::Array<double, 1>& elements,
                      const Time& min_time, const Time& max_time) {
            return std::make_shared<SpiceKeplerOrbit>(elements, min_time,
                                                      max_time);
          }),
          "elements"_a, "min_time"_a = Time::min_valid_time,
          "max_time"_a = Time::max_valid_time);
    c.def("orbit_data",
          nb::overload_cast<Time>(&SpiceKeplerOrbit::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def("orbit_data",
          nb::overload_cast<const TimeWithDerivative&>(
              &SpiceKeplerOrbit::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def_static("mu", &SpiceKeplerOrbit::mu, "Body_name"_a, doc("mu"));
    c.def_static("spice_conics", &SpiceKeplerOrbit::spice_conics, "elements"_a,
                 "T"_a, doc("spice_conics"));
    c.def_static("spice_oscelt", &SpiceKeplerOrbit::spice_oscelt, "Od"_a,
                 doc("spice_oscelt"));
    c.def_prop_ro("elements",
                  nb::overload_cast<>(&SpiceKeplerOrbit::elements, nb::const_),
                  doc("elements"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SpiceKeplerOrbit>();
  }
}
