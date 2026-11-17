// Python bindings for eci_tod_burl.h (converted from eci_tod_burl.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "eci_tod_burl.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_eci_tod_burl(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::EciTodBurl");
    nb::class_<EciTodBurl, CartesianInertial> c(m, "EciTodBurl", doc());
    c.def(nb::new_([](double X, double Y, double Z) {
            return std::make_shared<EciTodBurl>(X, Y, Z);
          }),
          "X"_a, "Y"_a, "Z"_a);
    c.def(nb::new_([](const std::array<double, 3>& Pos) {
            return std::make_shared<EciTodBurl>(Pos);
          }),
          "Pos"_a);
    c.def("convert_to_cf", &EciTodBurl::convert_to_cf, "T"_a,
          doc("convert_to_cf"));
    c.def("create", &EciTodBurl::create, "P"_a, doc("create"));
    c.def("reference_surface_intersect_approximate",
          &EciTodBurl::reference_surface_intersect_approximate, "Cl"_a,
          "Height_reference_surface"_a = 0,
          doc("reference_surface_intersect_approximate"));
    c.def("naif_code", &EciTodBurl::naif_code, doc("naif_code"));
    // ci_to_cf, ci_to_cf_with_vel and cf_to_ci_with_vel come from the
    // base class's binding (it returns the matrix; the C++ call is virtual).
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The %extend of eci_tod_burl.i.
    c.def_static(
        "set_delta_ut1", [](double v) { EciTodBurl::delta_ut1 = v; }, "v"_a);
    c.def_static("get_delta_ut1", []() { return EciTodBurl::delta_ut1; });
    cxx_python_rules_nb::register_type<EciTodBurl>();
  }
}
