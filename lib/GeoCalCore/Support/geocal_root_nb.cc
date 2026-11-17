// Python bindings for geocal_root.h (converted from geocal_root.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_root.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_geocal_root(nb::module_& m)
{
  m.def("root",
        nb::overload_cast<const VFunctor&, const blitz::Array<double, 1>&,
                          double>(&root),
        "F"_a, "Initial"_a, "Residual"_a = 1e-8,
        cxx_python_rules_nb::doc("GeoCal::root"));
  m.def(
      "root",
      nb::overload_cast<const DFunctor&, double, double, double, double>(&root),
      "F"_a, "Xmin"_a, "Xmax"_a, "Eps"_a = 1e-8, "Eps_abs"_a = 1e-10,
      cxx_python_rules_nb::doc("GeoCal::root"));
  m.def("root_with_derivative", &root_with_derivative, "F"_a, "Xmin"_a,
        "Xmax"_a, "Eps"_a = 1e-8, "Eps_abs"_a = 1e-10,
        cxx_python_rules_nb::doc("GeoCal::root_with_derivative"));
  m.def("root_list",
        nb::overload_cast<const DFunctor&, double, double, double, double>(
            &root_list),
        "F"_a, "Xmin"_a, "Xmax"_a, "Root_minimum_spacing"_a,
        "Residual"_a = 1e-8, cxx_python_rules_nb::doc("GeoCal::root_list"));
}
