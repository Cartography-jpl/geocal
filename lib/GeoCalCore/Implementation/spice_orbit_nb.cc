// Python bindings for spice_orbit.h (converted from spice_orbit.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "spice_orbit.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_spice_orbit(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SpiceOrbit");
    nb::class_<SpiceOrbit, Orbit> c(m, "SpiceOrbit", doc());
    c.attr("ISS_ID") = static_cast<int>(SpiceOrbit::ISS_ID);
    c.def(nb::new_([](int Satellite_id, const std::string& Kernel_name,
                      int Body_id) {
            return std::make_shared<SpiceOrbit>(Satellite_id, Kernel_name,
                                                Body_id);
          }),
          "Satellite_id"_a, "Kernel_name"_a = "",
          "Body_id"_a = static_cast<int>(Ecr::EARTH_NAIF_CODE));
    c.def("orbit_data",
          nb::overload_cast<Time>(&SpiceOrbit::orbit_data, nb::const_), "T"_a,
          doc("orbit_data"));
    c.def("orbit_data",
          nb::overload_cast<const TimeWithDerivative&>(&SpiceOrbit::orbit_data,
                                                       nb::const_),
          "T"_a, doc("orbit_data"));
    c.def_prop_ro("satellite_id",
                  nb::overload_cast<>(&SpiceOrbit::satellite_id, nb::const_),
                  doc("satellite_id"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SpiceOrbit>();
  }
}
