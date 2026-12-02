// Python bindings for geocal_time.h (converted from geocal_time_include.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_time.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// (geocal_time_include.i's %pickle_vector for Vector_Time is the
// pickle_vector call below.)
void init_geocal_time_include(nb::module_& m)
{
  {
    auto c = cxx_python_rules_nb::unhashable(nb::bind_vector<std::vector<Time>>(
        m, "Vector_Time", nb::dynamic_attr(), nb::is_weak_referenceable()));
    cxx_python_rules_nb::pickle_vector(c);
  }
  {
    auto c = cxx_python_rules_nb::unhashable(
        nb::bind_vector<std::vector<std::shared_ptr<Time>>>(
            m, "Vector_Time2", nb::dynamic_attr(),
            nb::is_weak_referenceable()));
    cxx_python_rules_nb::pickle_vector(c);
  }
}
