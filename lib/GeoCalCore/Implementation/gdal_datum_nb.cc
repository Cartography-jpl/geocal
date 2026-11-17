// Python bindings for gdal_datum.h, ecr.h, raster_image_multi_band_variable.h, image_ground_connection.h (converted from gdal_datum.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "gdal_datum.h"
#include "ecr.h"
#include "raster_image_multi_band_variable.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_gdal_datum(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GdalDatum");
    nb::class_<GdalDatum, Datum> c(m, "GdalDatum", doc());
    c.def(nb::new_([](const std::string& Fname, int Band_id, int Number_tile,
                      int Tile_number_line, int Tile_number_sample) {
            return std::make_shared<GdalDatum>(Fname, Band_id, Number_tile,
                                               Tile_number_line,
                                               Tile_number_sample);
          }),
          "Fname"_a, "Band_id"_a = 1, "Number_tile"_a = 4,
          "Tile_number_line"_a = -1, "Tile_number_sample"_a = -1);
    c.def(nb::new_([](const std::shared_ptr<GdalRasterImage>& Map_file) {
            return std::make_shared<GdalDatum>(Map_file);
          }),
          "Map_file"_a);
    c.def("undulation",
          nb::overload_cast<const GroundCoordinate&>(&GdalDatum::undulation,
                                                     nb::const_),
          "Gc"_a, doc("undulation"));
    c.def_prop_ro("map_file",
                  nb::overload_cast<>(&GdalDatum::map_file, nb::const_),
                  doc("map_file"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<GdalDatum>();
  }
}
