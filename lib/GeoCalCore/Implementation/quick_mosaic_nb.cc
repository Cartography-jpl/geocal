// Python bindings for quick_mosaic.h, image_ground_connection.h (converted from quick_mosaic.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "quick_mosaic.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_quick_mosaic(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::QuickMosaic");
    nb::class_<QuickMosaic, CalcRaster> c(m, "QuickMosaic", doc());
    c.def(nb::new_([](const MapInfo& Mi,
                      const std::vector<std::shared_ptr<RasterImage>>& Img_list,
                      int Number_tile_line, int Number_tile_sample,
                      double Fill_value) {
            return std::make_shared<QuickMosaic>(
                Mi, Img_list, Number_tile_line, Number_tile_sample, Fill_value);
          }),
          "Mi"_a, "Img_list"_a, "Number_tile_line"_a = -1,
          "Number_tile_sample"_a = -1, "Fill_value"_a = 0.0);
    c.def_prop_ro("fill_value",
                  nb::overload_cast<>(&QuickMosaic::fill_value, nb::const_),
                  doc("fill_value"));
    c.def_prop_ro("image_list",
                  nb::overload_cast<>(&QuickMosaic::image_list, nb::const_),
                  doc("image_list"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<QuickMosaic>();
  }
}
