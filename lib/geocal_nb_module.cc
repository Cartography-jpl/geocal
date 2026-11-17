// The python extension module geocal_cxx._bindings. Each *_nb.cc file
// binds one header and has an init_<name> function, called below.
#include "geocal_nb_opaque.h"
#include "geocal_exception.h"

namespace nb = nanobind;

void geocal_nb_init_all(nb::module_& m);

NB_MODULE(_bindings, m)
{
  cxx_python_rules_nb::register_exceptions<GeoCal::Exception,
                                           GeoCal::TypeError>();
  cxx_python_rules_nb::init_module(m);
  cxx_python_rules_nb::bind_common_types(m);
  // Each binding file's init function, in %import order (geocal_nb_init.cc).
  geocal_nb_init_all(m);
}
