// Python bindings for sub_raster_image.h, image_ground_connection.h (converted from sub_raster_image.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "sub_raster_image.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_sub_raster_image(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SubRasterImage");
    nb::class_<SubRasterImage, RasterImageVariable> c(m, "SubRasterImage",
                                                      doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Raster_image,
                      int Start_line, int Start_sample, int Number_line,
                      int Number_sample) {
            return std::make_shared<SubRasterImage>(Raster_image, Start_line,
                                                    Start_sample, Number_line,
                                                    Number_sample);
          }),
          "Raster_image"_a, "Start_line"_a, "Start_sample"_a, "Number_line"_a,
          "Number_sample"_a);
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Raster_image,
                      const std::vector<std::shared_ptr<GroundCoordinate>>& Pt,
                      int boundary) {
            return std::make_shared<SubRasterImage>(Raster_image, Pt, boundary);
          }),
          "Raster_image"_a, "Pt"_a, "boundary"_a = 0);
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Raster_image,
                      const MapInfo& Mi, int boundary) {
            return std::make_shared<SubRasterImage>(Raster_image, Mi, boundary);
          }),
          "Raster_image"_a, "Mi"_a, "boundary"_a = 0);
    c.def_prop_ro("start_line",
                  nb::overload_cast<>(&SubRasterImage::start_line, nb::const_),
                  doc("start_line"));
    c.def_prop_ro(
        "start_sample",
        nb::overload_cast<>(&SubRasterImage::start_sample, nb::const_),
        doc("start_sample"));
    c.def_prop_ro(
        "full_raster_image",
        nb::overload_cast<>(&SubRasterImage::full_raster_image_ptr, nb::const_),
        doc("full_raster_image_ptr"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SubRasterImage>();
  }
}
