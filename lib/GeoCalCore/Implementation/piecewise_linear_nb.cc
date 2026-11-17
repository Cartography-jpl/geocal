// Python bindings for piecewise_linear.h (converted from piecewise_linear.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "piecewise_linear.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_piecewise_linear(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::PiecewiseLinear");
    nb::class_<PiecewiseLinear, WithParameter> c(m, "PiecewiseLinear", doc());
    nb::enum_<PiecewiseLinear::FunctionType>(c, "FunctionType",
                                             nb::is_arithmetic())
        .value("LINEAR", PiecewiseLinear::LINEAR)
        .value("CONSTANT", PiecewiseLinear::CONSTANT)
        .value("LINEAR_TO_ZERO", PiecewiseLinear::LINEAR_TO_ZERO)
        .export_values();
    c.def(
        nb::new_([](const std::vector<Time>& X, const blitz::Array<int, 1>& T) {
          return std::make_shared<PiecewiseLinear>(X, T);
        }),
        "X"_a, "T"_a);
    c.def("value", &PiecewiseLinear::value, "x"_a, doc("value"));
    c.def_prop_rw(
        "parameter_mask",
        nb::overload_cast<>(&PiecewiseLinear::parameter_mask, nb::const_),
        [](PiecewiseLinear& self, const blitz::Array<bool, 1>& v) {
          self.parameter_mask(v);
        },
        doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<PiecewiseLinear>();
  }
}
