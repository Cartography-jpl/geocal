// Python bindings for gdal_dem.h (converted from gdal_dem.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "gdal_dem.h"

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
                      int Band_id, bool Outside_dem_is_error, int Number_tile) {
            return std::make_shared<GdalDem>(Fname, D, Band_id,
                                             Outside_dem_is_error, Number_tile);
          }),
          "Fname"_a, "D"_a, "Band_id"_a = 1, "Outside_dem_is_error"_a = false,
          "Number_tile"_a = 4);
    c.def("elevation", &GdalDem::elevation, "Y_index"_a, "X_index"_a,
          doc("elevation"));
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(&GdalDem::file_name, nb::const_),
                  doc("file_name"));
    c.def_prop_ro("resolved_file_name", &GdalDem::resolved_file_name,
                  doc("resolved_file_name"));
    c.def_prop_ro("band_id", nb::overload_cast<>(&GdalDem::band_id, nb::const_),
                  doc("band_id"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<GdalDem>();
  }
}
