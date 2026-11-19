// Python bindings for velocity_aberration.h (converted from velocity_aberration.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "velocity_aberration.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_velocity_aberration(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::VelocityAberration");
    nb::class_<VelocityAberration> c(m, "VelocityAberration", doc(),
                                     nb::dynamic_attr(),
                                     nb::is_weak_referenceable());
    c.def("velocity_aberration_apply",
          &VelocityAberration::velocity_aberration_apply, "Spacecraft_pos"_a,
          "Gc_no_aberration"_a, "Velocity_cf"_a,
          doc("velocity_aberration_apply"));
    c.def("velocity_aberration_reverse",
          &VelocityAberration::velocity_aberration_reverse, "Spacecraft_pos"_a,
          "Gc_with_aberration"_a, "Velocity_cf"_a,
          doc("velocity_aberration_reverse"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<VelocityAberration>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::NoVelocityAberration");
    nb::class_<NoVelocityAberration, VelocityAberration> c(
        m, "NoVelocityAberration", doc());
    c.def(nb::new_([]() { return std::make_shared<NoVelocityAberration>(); }));
    c.def("velocity_aberration_apply",
          &NoVelocityAberration::velocity_aberration_apply, "Spacecraft_pos"_a,
          "Gc_no_aberration"_a, "Velocity_cf"_a,
          doc("velocity_aberration_apply"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<NoVelocityAberration>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::VelocityAberrationFirstOrder");
    nb::class_<VelocityAberrationFirstOrder, VelocityAberration> c(
        m, "VelocityAberrationFirstOrder", doc());
    c.def(nb::new_(
        []() { return std::make_shared<VelocityAberrationFirstOrder>(); }));
    c.def("velocity_aberration_apply",
          &VelocityAberrationFirstOrder::velocity_aberration_apply,
          "Spacecraft_pos"_a, "Gc_no_aberration"_a, "Velocity_cf"_a,
          doc("velocity_aberration_apply"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<VelocityAberrationFirstOrder>();
  }
}
