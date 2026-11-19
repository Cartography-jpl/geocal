// Python bindings for statistic.h (converted from statistic.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "statistic.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_statistic(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Statistic");
    nb::class_<Statistic> c(m, "Statistic", doc(), nb::dynamic_attr(),
                            nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<Statistic>(); }));
    c.def("add", nb::overload_cast<double>(&Statistic::add), "x"_a, doc("add"));
    c.def("__iadd__", &Statistic::operator+=, "x"_a, nb::is_operator(),
          nb::rv_policy::reference_internal, doc("operator+="));
    c.def_prop_ro("min", nb::overload_cast<>(&Statistic::min, nb::const_),
                  doc("min"));
    c.def_prop_ro("max", nb::overload_cast<>(&Statistic::max, nb::const_),
                  doc("max"));
    c.def_prop_ro("mean", nb::overload_cast<>(&Statistic::mean, nb::const_),
                  doc("mean"));
    c.def_prop_ro("sigma", nb::overload_cast<>(&Statistic::sigma, nb::const_),
                  doc("sigma"));
    c.def_prop_ro("mean_abs",
                  nb::overload_cast<>(&Statistic::mean_abs, nb::const_),
                  doc("mean_abs"));
    c.def_prop_ro("min_index",
                  nb::overload_cast<>(&Statistic::min_index, nb::const_),
                  doc("min_index"));
    c.def_prop_ro("max_index",
                  nb::overload_cast<>(&Statistic::max_index, nb::const_),
                  doc("max_index"));
    c.def_prop_ro("count", nb::overload_cast<>(&Statistic::count, nb::const_),
                  doc("count"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Statistic>();
  }
}
