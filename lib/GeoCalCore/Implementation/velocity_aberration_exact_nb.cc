// Python bindings for velocity_aberration_exact.h (converted from velocity_aberration_exact.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "velocity_aberration_exact.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_velocity_aberration_exact(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::VelocityAberrationExact");
    nb::class_<VelocityAberrationExact, VelocityAberration> c(
        m, "VelocityAberrationExact", doc());
    c.def(
        nb::new_([]() { return std::make_shared<VelocityAberrationExact>(); }));
    c.def("aberration_calc",
          nb::overload_cast<const GroundCoordinate&, const GroundCoordinate&,
                            const std::array<double, 3>&, bool>(
              &VelocityAberrationExact::aberration_calc, nb::const_),
          "Spacecraft_pos"_a, "Gc_uncorrected"_a, "Velocity_cf"_a,
          "Forward_calc"_a = true, doc("aberration_calc"));
    c.def("velocity_aberration_apply",
          &VelocityAberrationExact::velocity_aberration_apply,
          "Spacecraft_pos"_a, "Gc_no_aberration"_a, "Velocity_cf"_a,
          doc("velocity_aberration_apply"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<VelocityAberrationExact>();
  }
}
