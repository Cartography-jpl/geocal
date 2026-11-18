// Python bindings for map_reprojected_image.h, image_ground_connection.h (converted from map_reprojected_image.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "map_reprojected_image.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_map_reprojected_image(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MapReprojectedImage");
    nb::class_<MapReprojectedImage, RasterImageVariable> c(
        m, "MapReprojectedImage", doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Img_in,
                      const MapInfo& Mi, int Line_avg, int Sample_avg) {
            return std::make_shared<MapReprojectedImage>(Img_in, Mi, Line_avg,
                                                         Sample_avg);
          }),
          "Img_in"_a, "Mi"_a, "Line_avg"_a = -1, "Sample_avg"_a = -1);
    c.def_prop_ro(
        "raw_image",
        nb::overload_cast<>(&MapReprojectedImage::raw_image_ptr, nb::const_),
        doc("raw_image_ptr"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_init(c, 1, {"raw_image", "map_info"});
    cxx_python_rules_nb::register_type<MapReprojectedImage>();
  }
}
