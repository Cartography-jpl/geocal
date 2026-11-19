// Python bindings for generic_object_map.h (converted from generic_object_map.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "generic_object_map.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_generic_object_map(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GenericObjectMap");
    nb::class_<GenericObjectMap> c(m, "GenericObjectMap", doc(),
                                   nb::dynamic_attr(),
                                   nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<GenericObjectMap>(); }));
    c.def("keys", &GenericObjectMap::keys, doc("keys"));
    c.def("set_generic", &GenericObjectMap::set_generic, "Key"_a, "V"_a,
          doc("set_generic"));
    c.def("get_generic", &GenericObjectMap::get_generic, "Key"_a,
          doc("get_generic"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The %pythoncode of generic_object_map.i (as the skeleton's): the
    // mapping protocol and attribute access.
    c.def("__contains__", &GenericObjectMap::contains);
    c.def("__getitem__", &GenericObjectMap::get_generic);
    c.def("__setitem__", &GenericObjectMap::set_generic);
    c.def("__getattr__",
          [](const GenericObjectMap& self, const std::string& key) {
            auto v = self.get_generic(key);
            if(!v)
              throw nb::attribute_error(key.c_str());
            return v;
          });
    cxx_python_rules_nb::register_type<GenericObjectMap>();
  }
}
