// Python bindings for air_mspi_file.h (converted from air_mspi_file.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "air_mspi_file.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_air_mspi_file(nb::module_& m)
{
  m.def("air_mspi_permanent_file_name", &air_mspi_permanent_file_name,
        "Fname"_a,
        cxx_python_rules_nb::doc("GeoCal::air_mspi_permanent_file_name"));
  m.def("air_mspi_local_file_name", &air_mspi_local_file_name, "Fname"_a,
        cxx_python_rules_nb::doc("GeoCal::air_mspi_local_file_name"));
}
