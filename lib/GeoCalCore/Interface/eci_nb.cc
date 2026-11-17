// Python bindings for eci.h (converted from eci.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "eci.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_eci(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Eci");
    nb::class_<Eci, CartesianInertial> c(m, "Eci", doc());
    c.def(nb::new_([](double X, double Y, double Z) {
            return std::make_shared<Eci>(X, Y, Z);
          }),
          "X"_a, "Y"_a, "Z"_a);
    c.def(nb::new_([](const std::array<double, 3>& Pos) {
            return std::make_shared<Eci>(Pos);
          }),
          "Pos"_a);
    c.def(nb::new_([](const Ecr& P, const Time& T) {
            return std::make_shared<Eci>(P, T);
          }),
          "P"_a, "T"_a);
    c.def(nb::new_([](const GroundCoordinate& Gc, const Time& T) {
            return std::make_shared<Eci>(Gc, T);
          }),
          "Gc"_a, "T"_a);
    c.def("convert_to_cf", &Eci::convert_to_cf, "T"_a, doc("convert_to_cf"));
    c.def("create", &Eci::create, "P"_a, doc("create"));
    c.def("reference_surface_intersect_approximate",
          &Eci::reference_surface_intersect_approximate, "Cl"_a,
          "Height_reference_surface"_a = 0,
          doc("reference_surface_intersect_approximate"));
    c.def("naif_code", &Eci::naif_code, doc("naif_code"));
    // ci_to_cf, ci_to_cf_with_vel and cf_to_ci_with_vel come from the
    // base class's binding (it returns the matrix; the C++ call is virtual).
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Eci>();
  }
}
