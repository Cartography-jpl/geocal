// Python bindings for jia_sample.h (converted from jia_sample.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "jia_sample.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_jia_sample(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::JiaSample");
    nb::class_<JiaSample> c(m, "JiaSample", doc(), nb::dynamic_attr(),
                            nb::is_weak_referenceable());
    c.def(nb::new_([](int Blah) { return std::make_shared<JiaSample>(Blah); }),
          "Blah"_a);
    c.def("jia_func", &JiaSample::jia_func, doc("jia_func"));
    c.def_prop_ro("blah", nb::overload_cast<>(&JiaSample::blah, nb::const_),
                  doc("blah"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<JiaSample>();
  }
}
