// Python bindings for dem_to_raster.h, image_ground_connection.h (converted from dem_to_raster.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "dem_to_raster.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_dem_to_raster(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::DemToRaster");
    nb::class_<DemToRaster, CalcRaster> c(m, "DemToRaster", doc());
    c.def(nb::new_([](const std::shared_ptr<Dem>& D, const MapInfo& Mi) {
            return std::make_shared<DemToRaster>(D, Mi);
          }),
          "D"_a, "Mi"_a);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<DemToRaster>();
  }
}
