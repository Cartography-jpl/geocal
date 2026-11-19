// Python bindings for covariance.h (converted from covariance.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "covariance.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_covariance(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Covariance");
    nb::class_<Covariance> c(m, "Covariance", doc(), nb::dynamic_attr(),
                             nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<Covariance>(); }));
    c.def("add", &Covariance::add, "x1"_a, "x2"_a, doc("add"));
    c.def_prop_ro("count", nb::overload_cast<>(&Covariance::count, nb::const_),
                  doc("count"));
    c.def_prop_ro("mean1", nb::overload_cast<>(&Covariance::mean1, nb::const_),
                  doc("mean1"));
    c.def_prop_ro("mean2", nb::overload_cast<>(&Covariance::mean2, nb::const_),
                  doc("mean2"));
    c.def_prop_ro("covariance",
                  nb::overload_cast<>(&Covariance::covariance, nb::const_),
                  doc("covariance"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Covariance>();
  }
}
