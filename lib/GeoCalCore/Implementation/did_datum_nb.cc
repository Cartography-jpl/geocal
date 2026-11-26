// Python bindings for did_datum.h (converted from did_datum.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "did_datum.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_did_datum(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::DidDatum");
    nb::class_<DidDatum, Datum> c(m, "DidDatum", doc());
    c.def(nb::new_([](const std::string& Fname) {
            return std::make_shared<DidDatum>(Fname);
          }),
          "Fname"_a);
    c.def("undulation",
          nb::overload_cast<const GroundCoordinate&>(&DidDatum::undulation,
                                                     nb::const_),
          "Gc"_a, doc("undulation"));
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(&DidDatum::file_name, nb::const_),
                  doc("file_name"));
    c.def_prop_ro("resolved_file_name", &DidDatum::resolved_file_name,
                  doc("resolved_file_name"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<DidDatum>();
  }
}
