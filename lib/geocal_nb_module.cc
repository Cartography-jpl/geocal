// The python extension module geocal_cxx._bindings. Each *_nb.cc file
// binds one header and has an init_<name> function, called below.
#include "geocal_nb_opaque.h"
#include "geocal_exception.h"

namespace nb = nanobind;

void init_generic_object(nb::module_& m);
void init_geocal_exception(nb::module_& m);
void init_serialize_function(nb::module_& m);

NB_MODULE(_bindings, m)
{
  cxx_python_rules_nb::register_exceptions<GeoCal::Exception,
                                           GeoCal::TypeError>();
  cxx_python_rules_nb::init_module(m);
  cxx_python_rules_nb::bind_common_types(m);
  // A class has to be bound before any class that has it as its nanobind
  // base (nb::class_<Derived, Base>), so the order matters.
  init_generic_object(m);
  init_geocal_exception(m);
  init_serialize_function(m);
}
