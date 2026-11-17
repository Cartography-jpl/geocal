// Python bindings for combine_orbit.h (converted from combine_orbit.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "combine_orbit.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_combine_orbit(nb::module_& m)
{
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): Orbit; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs("GeoCal::CombineOrbit");
    nb::class_<CombineOrbit> c(m, "CombineOrbit", doc());
    c.def(nb::new_([]() { return std::make_shared<CombineOrbit>(); }));
    c.def("add_orbit", &CombineOrbit::add_orbit, "orb"_a, doc("add_orbit"));
    c.def("orbit_data",
          nb::overload_cast<Time>(&CombineOrbit::orbit_data, nb::const_), "T"_a,
          doc("orbit_data"));
    c.def("orbit_data",
          nb::overload_cast<const TimeWithDerivative&>(
              &CombineOrbit::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def_prop_ro("orbit_list",
                  nb::overload_cast<>(&CombineOrbit::orbit_list, nb::const_),
                  doc("orbit_list"));
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CombineOrbit>();
  }
}
