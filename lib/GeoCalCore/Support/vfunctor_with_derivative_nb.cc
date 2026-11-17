// Python bindings for vfunctor_with_derivative.h (converted from vfunctor_with_derivative.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "vfunctor_with_derivative.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_vfunctor_with_derivative(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::VFunctorWithDerivative");
    nb::class_<VFunctorWithDerivative, VFunctor> c(m, "VFunctorWithDerivative",
                                                   doc());
    c.def("df",
          nb::overload_cast<const blitz::Array<double, 1>&>(
              &VFunctorWithDerivative::df, nb::const_),
          "X"_a, doc("df"));
    c.def(
        "f_and_df",
        [](const VFunctorWithDerivative& self,
           const blitz::Array<double, 1>& X) {
          blitz::Array<double, 1> out0{};
          blitz::Array<double, 2> out1{};
          self.f_and_df(X, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "X"_a, doc("f_and_df"));
    cxx_python_rules_nb::register_type<VFunctorWithDerivative>();
  }
}
