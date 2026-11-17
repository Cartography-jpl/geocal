// Python bindings for eci_tod.h (converted from eci_tod.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "eci_tod.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_eci_tod(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::EciTod");
    nb::class_<EciTod, CartesianInertial> c(m, "EciTod", doc());
    c.def(nb::new_([](const Eci& Eci_coor, const Time& T) {
            return std::make_shared<EciTod>(Eci_coor, T);
          }),
          "Eci_coor"_a, "T"_a);
    c.def(nb::new_([](double X, double Y, double Z) {
            return std::make_shared<EciTod>(X, Y, Z);
          }),
          "X"_a, "Y"_a, "Z"_a);
    c.def(nb::new_([](const std::array<double, 3>& Pos) {
            return std::make_shared<EciTod>(Pos);
          }),
          "Pos"_a);
    c.def(nb::new_([](const Ecr& P, const Time& T) {
            return std::make_shared<EciTod>(P, T);
          }),
          "P"_a, "T"_a);
    c.def(nb::new_([](const GroundCoordinate& Gc, const Time& T) {
            return std::make_shared<EciTod>(Gc, T);
          }),
          "Gc"_a, "T"_a);
    c.def("convert_to_cf", &EciTod::convert_to_cf, "T"_a, doc("convert_to_cf"));
    c.def("create", &EciTod::create, "P"_a, doc("create"));
    c.def("reference_surface_intersect_approximate",
          &EciTod::reference_surface_intersect_approximate, "Cl"_a,
          "Height_reference_surface"_a = 0,
          doc("reference_surface_intersect_approximate"));
    c.def("to_eci", &EciTod::to_eci, "T"_a, doc("to_eci"));
    c.def("naif_code", &EciTod::naif_code, doc("naif_code"));
    // ci_to_cf, ci_to_cf_with_vel and cf_to_ci_with_vel come from the
    // base class's binding (it returns the matrix; the C++ call is virtual).
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<EciTod>();
  }
}
