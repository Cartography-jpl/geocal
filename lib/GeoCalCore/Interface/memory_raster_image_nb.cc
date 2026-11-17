// Python bindings for memory_raster_image.h, image_ground_connection.h (converted from memory_raster_image.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "memory_raster_image.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_memory_raster_image(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MemoryRasterImage");
    nb::class_<MemoryRasterImage, RasterImageVariable> c(m, "MemoryRasterImage",
                                                         doc());
    c.def(nb::new_([](int Number_line, int Number_sample) {
            return std::make_shared<MemoryRasterImage>(Number_line,
                                                       Number_sample);
          }),
          "Number_line"_a, "Number_sample"_a);
    c.def(nb::new_([](int Number_line, int Number_sample, int Fill_value) {
            return std::make_shared<MemoryRasterImage>(
                Number_line, Number_sample, Fill_value);
          }),
          "Number_line"_a, "Number_sample"_a, "Fill_value"_a);
    c.def(nb::new_([](const RasterImage& Img, int Number_line_to_read,
                      int Number_sample_to_read) {
            return std::make_shared<MemoryRasterImage>(Img, Number_line_to_read,
                                                       Number_sample_to_read);
          }),
          "Img"_a, "Number_line_to_read"_a = -1,
          "Number_sample_to_read"_a = -1);
    c.def(nb::new_([](const MapInfo& Mi) {
            return std::make_shared<MemoryRasterImage>(Mi);
          }),
          "Mi"_a);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<MemoryRasterImage>();
  }
}
