// Python bindings for spot_orbit.h (converted from spot_orbit.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "spot_orbit.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_spot_orbit(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SpotOrbit");
    nb::class_<SpotOrbit, Orbit> c(m, "SpotOrbit", doc());
    c.def(nb::new_([](const std::vector<Time>& Ephemeris_time,
                      const blitz::Array<double, 2>& Ephemeris,
                      const std::vector<Time>& Attitude_time,
                      const blitz::Array<double, 2>& Ypr) {
            return std::make_shared<SpotOrbit>(Ephemeris_time, Ephemeris,
                                               Attitude_time, Ypr);
          }),
          "Ephemeris_time"_a, "Ephemeris"_a, "Attitude_time"_a, "Ypr"_a);
    c.def("orbit_data",
          nb::overload_cast<Time>(&SpotOrbit::orbit_data, nb::const_), "T"_a,
          doc("orbit_data"));
    c.def("orbit_data",
          nb::overload_cast<const TimeWithDerivative&>(&SpotOrbit::orbit_data,
                                                       nb::const_),
          "T"_a, doc("orbit_data"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SpotOrbit>();
  }
}
