// Python bindings for rsm_nitf.h, image_ground_connection.h (converted from rsm_nitf.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm_nitf.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rsm_nitf(nb::module_& m)
{
  m.def("rsm_write_nitf", &rsm_write_nitf, "Fname"_a, "R"_a,
        cxx_python_rules_nb::doc("GeoCal::rsm_write_nitf"));
  m.def("rsm_read_nitf", &rsm_read_nitf, "Fname"_a, "Naif_code"_a,
        cxx_python_rules_nb::doc("GeoCal::rsm_read_nitf"));
  m.def("glas_gfm_write_nitf", &glas_gfm_write_nitf, "Fname"_a, "Igc"_a,
        cxx_python_rules_nb::doc("GeoCal::glas_gfm_write_nitf"));
  m.def("glas_gfm_read_nitf", &glas_gfm_read_nitf, "Fname"_a, "Naif_code"_a,
        cxx_python_rules_nb::doc("GeoCal::glas_gfm_read_nitf"));
}
