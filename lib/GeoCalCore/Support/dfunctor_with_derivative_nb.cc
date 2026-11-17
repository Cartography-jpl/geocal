// Python bindings for dfunctor_with_derivative.h (converted from dfunctor_with_derivative.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "dfunctor_with_derivative.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_dfunctor_with_derivative(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::DFunctorWithDerivative");
    nb::class_<DFunctorWithDerivative, DFunctor> c(m, "DFunctorWithDerivative",
                                                   doc());
    c.def("df", &DFunctorWithDerivative::df, "X"_a, doc("df"));
    c.def("f_with_derivative", &DFunctorWithDerivative::f_with_derivative,
          "X"_a, doc("f_with_derivative"));
    cxx_python_rules_nb::register_type<DFunctorWithDerivative>();
  }
}
