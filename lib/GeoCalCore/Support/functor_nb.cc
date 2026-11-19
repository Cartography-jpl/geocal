// Python bindings for functor.h (converted from functor.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "functor.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_functor(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::DFunctor");
    nb::class_<DFunctor> c(m, "DFunctor", doc(), nb::dynamic_attr(),
                           nb::is_weak_referenceable());
    c.def("__call__", &DFunctor::operator(), "X"_a, doc("operator()"));
    cxx_python_rules_nb::register_type<DFunctor>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::VFunctor");
    nb::class_<VFunctor> c(m, "VFunctor", doc(), nb::dynamic_attr(),
                           nb::is_weak_referenceable());
    c.def("__call__", &VFunctor::operator(), "X"_a, doc("operator()"));
    cxx_python_rules_nb::register_type<VFunctor>();
  }
}
