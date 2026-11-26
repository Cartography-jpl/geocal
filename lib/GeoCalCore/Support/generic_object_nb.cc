// Python bindings for generic_object.h (converted from generic_object.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "generic_object.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// Not converted, not needed: an out typemap for GenericObject (the type registry's caster returns the most derived python type) (3x)
void init_generic_object(nb::module_& m)
{
  m.def("geocal_version", &geocal_version,
        cxx_python_rules_nb::doc("GeoCal::geocal_version"));
  nb::enum_<ThreadSafety>(m, "ThreadSafety",
                          cxx_python_rules_nb::doc("GeoCal::ThreadSafety"))
      .value("NOT_THREAD_SAFE", ThreadSafety::NOT_THREAD_SAFE)
      .value("COPYABLE", ThreadSafety::COPYABLE)
      .value("THREAD_SAFE", ThreadSafety::THREAD_SAFE);
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GenericObject");
    nb::class_<GenericObject> c(m, "GenericObject", doc(), nb::dynamic_attr(),
                                nb::is_weak_referenceable());
    // SWIG's implicit default constructor (the .i declares none).
    c.def(nb::new_([]() { return std::make_shared<GenericObject>(); }));
    // Module functions, not properties: nanobind can't make GenericObject
    // (a virtual base) the python base of the other classes, so a
    // property here would only be on GenericObject itself.
    m.def(
        "thread_safety",
        [](const std::shared_ptr<GenericObject>& Obj) {
          return Obj->thread_safety();
        },
        "Obj"_a, doc("thread_safety"));
    m.def(
        "thread_unsafe_reason",
        [](const std::shared_ptr<GenericObject>& Obj) {
          return Obj->thread_unsafe_reason();
        },
        "Obj"_a, doc("thread_unsafe_reason"));
    cxx_python_rules_nb::register_type<GenericObject>();
  }
}
