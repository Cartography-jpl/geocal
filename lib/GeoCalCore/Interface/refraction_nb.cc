// Python bindings for refraction.h (converted from refraction.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "refraction.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_refraction(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Refraction");
    nb::class_<Refraction> c(m, "Refraction", doc(), nb::dynamic_attr(),
                             nb::is_weak_referenceable());
    c.def("refraction_apply", &Refraction::refraction_apply, "Spacecraft_pos"_a,
          "Gc_no_refraction"_a, doc("refraction_apply"));
    c.def("refraction_reverse", &Refraction::refraction_reverse,
          "Spacecraft_pos"_a, "Gc_with_refraction"_a,
          doc("refraction_reverse"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Refraction>();
  }
}
