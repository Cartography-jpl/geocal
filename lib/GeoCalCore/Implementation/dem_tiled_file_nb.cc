// Python bindings for dem_tiled_file.h (converted from dem_tiled_file.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "dem_tiled_file.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_dem_tiled_file(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::DemTiledFile");
    nb::class_<DemTiledFile, DemMapInfo> c(m, "DemTiledFile", doc());
    c.def("reset_number_swap", &DemTiledFile::reset_number_swap,
          doc("reset_number_swap"));
    c.def_prop_ro("number_tile",
                  nb::overload_cast<>(&DemTiledFile::number_tile, nb::const_),
                  doc("number_tile"));
    c.def_prop_ro(
        "number_line_per_tile",
        nb::overload_cast<>(&DemTiledFile::number_line_per_tile, nb::const_),
        doc("number_line_per_tile"));
    c.def_prop_ro(
        "number_sample_per_tile",
        nb::overload_cast<>(&DemTiledFile::number_sample_per_tile, nb::const_),
        doc("number_sample_per_tile"));
    c.def_prop_ro("number_swap",
                  nb::overload_cast<>(&DemTiledFile::number_swap, nb::const_),
                  doc("number_swap"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<DemTiledFile>();
  }
}
