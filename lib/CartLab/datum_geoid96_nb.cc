// Python bindings for datum_geoid96.h (converted from datum_geoid96.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "datum_geoid96.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_datum_geoid96(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::DatumGeoid96");
    nb::class_<DatumGeoid96, Datum> c(m, "DatumGeoid96", doc());
    c.def(nb::new_([](const std::string& Fname) {
            return std::make_shared<DatumGeoid96>(Fname);
          }),
          "Fname"_a = "");
    c.def("undulation",
          nb::overload_cast<const GroundCoordinate&>(&DatumGeoid96::undulation,
                                                     nb::const_),
          "Gc"_a, doc("undulation"));
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(&DatumGeoid96::file_name, nb::const_),
                  doc("file_name"));
    c.def_prop_ro("resolved_file_name", &DatumGeoid96::resolved_file_name,
                  doc("resolved_file_name"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<DatumGeoid96>();
  }
}
