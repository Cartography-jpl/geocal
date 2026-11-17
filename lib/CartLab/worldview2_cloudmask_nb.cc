// Python bindings for worldview2_cloudmask.h, raster_image_multi_band_variable.h, image_ground_connection.h (converted from worldview2_cloudmask.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "worldview2_cloudmask.h"
#include "raster_image_multi_band_variable.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_worldview2_cloudmask(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::WorldView2CloudMask");
    nb::class_<WorldView2CloudMask, CalcRaster> c(m, "WorldView2CloudMask",
                                                  doc());
    c.attr("CLEAR") = static_cast<int>(WorldView2CloudMask::CLEAR);
    c.attr("SHADOW") = static_cast<int>(WorldView2CloudMask::SHADOW);
    c.attr("CLOUDY") = static_cast<int>(WorldView2CloudMask::CLOUDY);
    c.def(nb::new_([](const RasterImageMultiBand& Mul_spec_data,
                      int Min_cloud_size, double Cloud_threshold,
                      double Shadow_threshold) {
            return std::make_shared<WorldView2CloudMask>(
                Mul_spec_data, Min_cloud_size, Cloud_threshold,
                Shadow_threshold);
          }),
          "Mul_spec_data"_a, "Min_cloud_size"_a, "Cloud_threshold"_a,
          "Shadow_threshold"_a);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<WorldView2CloudMask>();
  }
}
