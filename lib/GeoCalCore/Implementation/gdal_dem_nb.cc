// Python bindings for gdal_dem.h (converted from gdal_dem.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "gdal_dem.h"
#include <nanobind/stl/optional.h>

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_gdal_dem(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GdalDem");
    nb::class_<GdalDem, DemTiledFile> c(m, "GdalDem", doc());
    c.def(nb::new_([](const std::string& Fname) {
            return std::make_shared<GdalDem>(Fname);
          }),
          "Fname"_a);
    c.def(nb::new_([](const std::string& Fname, const std::shared_ptr<Datum>& D,
                      int Band_id, bool Outside_dem_is_error, int Number_tile,
                      int Tile_number_line, int Tile_number_sample,
                      const std::optional<double>& Height_scale) {
            return std::make_shared<GdalDem>(
                Fname, D, Band_id, Outside_dem_is_error, Number_tile,
                Tile_number_line, Tile_number_sample, Height_scale);
          }),
          "Fname"_a, "D"_a, "Band_id"_a = 1, "Outside_dem_is_error"_a = false,
          "Number_tile"_a = 4, "Tile_number_line"_a = -1,
          "Tile_number_sample"_a = -1, "Height_scale"_a = nb::none());
    c.def("elevation", &GdalDem::elevation, "Y_index"_a, "X_index"_a,
          doc("elevation"));
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(&GdalDem::file_name, nb::const_),
                  doc("file_name"));
    c.def_prop_ro("resolved_file_name", &GdalDem::resolved_file_name,
                  doc("resolved_file_name"));
    c.def_prop_ro("height_scale", &GdalDem::height_scale, doc("height_scale"));
    c.def_prop_ro("height_scale_argument", &GdalDem::height_scale_argument,
                  doc("height_scale_argument"));
    c.def_prop_ro("band_id", nb::overload_cast<>(&GdalDem::band_id, nb::const_),
                  doc("band_id"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<GdalDem>();
  }
}
