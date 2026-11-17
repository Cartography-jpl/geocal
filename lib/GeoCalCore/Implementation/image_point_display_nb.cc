// Python bindings for image_point_display.h, ecr.h, raster_image_multi_band_variable.h, image_ground_connection.h (converted from image_point_display.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "image_point_display.h"
#include "ecr.h"
#include "raster_image_multi_band_variable.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_image_point_display(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ImagePointDisplay");
    nb::class_<ImagePointDisplay, GdalRasterImage> c(m, "ImagePointDisplay",
                                                     doc());
    c.def(nb::new_([](const std::shared_ptr<GDALDataset>& Data_set, int Band_id,
                      int Number_tile) {
            return std::make_shared<ImagePointDisplay>(Data_set, Band_id,
                                                       Number_tile);
          }),
          "Data_set"_a, "Band_id"_a = 1, "Number_tile"_a = 4);
    c.def(nb::new_([](const std::string& Fname, const std::string& Driver_name,
                      const MapInfo& M, int Dt, const std::string& Options,
                      int Number_tile, int Tile_number_line,
                      int Tile_number_sample) {
            return std::make_shared<ImagePointDisplay>(
                Fname, Driver_name, M, Dt, Options, Number_tile,
                Tile_number_line, Tile_number_sample);
          }),
          "Fname"_a, "Driver_name"_a, "M"_a, "Dt"_a, "Options"_a = "",
          "Number_tile"_a = 4, "Tile_number_line"_a = -1,
          "Tile_number_sample"_a = -1);
    c.def(nb::new_([](const std::string& Fname, const std::string& Driver_name,
                      int Number_line, int Number_sample, int Dt,
                      const std::string& Options, int Number_tile,
                      int Tile_number_line, int Tile_number_sample) {
            return std::make_shared<ImagePointDisplay>(
                Fname, Driver_name, Number_line, Number_sample, Dt, Options,
                Number_tile, Tile_number_line, Tile_number_sample);
          }),
          "Fname"_a, "Driver_name"_a, "Number_line"_a, "Number_sample"_a,
          "Dt"_a, "Options"_a = "", "Number_tile"_a = 4,
          "Tile_number_line"_a = -1, "Tile_number_sample"_a = -1);
    c.def("image_point",
          nb::overload_cast<const ImageCoordinate&, int>(
              &ImagePointDisplay::image_point),
          "Ic"_a, "Cindex"_a, doc("image_point"));
    c.def("image_point",
          nb::overload_cast<const GroundCoordinate&, int>(
              &ImagePointDisplay::image_point),
          "Gc"_a, "Cindex"_a, doc("image_point"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<ImagePointDisplay>();
  }
}
