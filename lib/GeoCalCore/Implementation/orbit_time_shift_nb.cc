// Python bindings for orbit_time_shift.h (converted from orbit_time_shift.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "orbit_time_shift.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_orbit_time_shift(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::OrbitTimeShift");
    nb::class_<OrbitTimeShift, Orbit> c(m, "OrbitTimeShift", doc());
    c.def(nb::new_([](const std::shared_ptr<Orbit>& Orbit_original,
                      double Time_shift) {
            return std::make_shared<OrbitTimeShift>(Orbit_original, Time_shift);
          }),
          "Orbit_original"_a, "Time_shift"_a);
    c.def("orbit_data",
          nb::overload_cast<Time>(&OrbitTimeShift::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def("orbit_data",
          nb::overload_cast<const TimeWithDerivative&>(
              &OrbitTimeShift::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def_prop_ro(
        "orbit_original",
        nb::overload_cast<>(&OrbitTimeShift::orbit_original, nb::const_),
        doc("orbit_original"));
    c.def_prop_ro("time_shift",
                  nb::overload_cast<>(&OrbitTimeShift::time_shift, nb::const_),
                  doc("time_shift"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<OrbitTimeShift>();
  }
}
