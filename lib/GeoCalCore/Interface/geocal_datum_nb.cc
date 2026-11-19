// Python bindings for geocal_datum.h (converted from geocal_datum.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_datum.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_geocal_datum(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Datum");
    nb::class_<Datum> c(m, "Datum", doc(), nb::dynamic_attr(),
                        nb::is_weak_referenceable());
    c.def("undulation",
          nb::overload_cast<const GroundCoordinate&>(&Datum::undulation,
                                                     nb::const_),
          "Gc"_a, doc("undulation"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<Datum>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SimpleDatum");
    nb::class_<SimpleDatum, Datum> c(m, "SimpleDatum", doc());
    c.def(nb::new_([](double U) { return std::make_shared<SimpleDatum>(U); }),
          "U"_a = 0.0);
    c.def("undulation",
          nb::overload_cast<const GroundCoordinate&>(&SimpleDatum::undulation,
                                                     nb::const_),
          "Gc"_a, doc("undulation"));
    c.def_prop_ro("u", nb::overload_cast<>(&SimpleDatum::u, nb::const_),
                  doc("u"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SimpleDatum>();
  }
}
