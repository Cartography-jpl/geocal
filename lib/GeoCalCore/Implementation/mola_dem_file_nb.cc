// Python bindings for mola_dem_file.h (converted from mola_dem_file.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "mola_dem_file.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_mola_dem_file(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MolaDemFile");
    nb::class_<MolaDemFile, GdalDem> c(m, "MolaDemFile", doc());
    c.def(nb::new_([](const std::string& Fname, bool Outside_dem_is_error,
                      int Number_tile, int Tile_number_line,
                      int Tile_number_sample) {
            return std::make_shared<MolaDemFile>(Fname, Outside_dem_is_error,
                                                 Number_tile, Tile_number_line,
                                                 Tile_number_sample);
          }),
          "Fname"_a, "Outside_dem_is_error"_a = false, "Number_tile"_a = 4,
          "Tile_number_line"_a = -1, "Tile_number_sample"_a = -1);
    c.def("elevation", &MolaDemFile::elevation, "Y_index"_a, "X_index"_a,
          doc("elevation"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<MolaDemFile>();
  }
}
