// Python bindings for dem_map_info_offset.h (converted from dem_map_info_offset.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "dem_map_info_offset.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_dem_map_info_offset(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::DemMapInfoOffset");
    nb::class_<DemMapInfoOffset, DemMapInfo> c(m, "DemMapInfoOffset", doc());
    c.def(nb::new_([](const std::shared_ptr<DemMapInfo>& Dem_underlying,
                      double Height_offset) {
            return std::make_shared<DemMapInfoOffset>(Dem_underlying,
                                                      Height_offset);
          }),
          "Dem_underlying"_a, "Height_offset"_a);
    c.def_prop_ro(
        "dem_underlying",
        nb::overload_cast<>(&DemMapInfoOffset::dem_underlying, nb::const_),
        doc("dem_underlying"));
    c.def_prop_ro(
        "height_offset",
        nb::overload_cast<>(&DemMapInfoOffset::height_offset, nb::const_),
        doc("height_offset"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<DemMapInfoOffset>();
  }
}
