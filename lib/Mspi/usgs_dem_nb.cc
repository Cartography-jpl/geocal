// Python bindings for usgs_dem.h, image_ground_connection.h (converted from usgs_dem.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "usgs_dem.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_usgs_dem(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::UsgsDemData");
    nb::class_<UsgsDemData, GdalCartLabMultifile> c(m, "UsgsDemData", doc());
    c.attr("FILL_VALUE") = static_cast<int>(UsgsDemData::FILL_VALUE);
    c.def(nb::new_([](const std::string& Dir, bool No_coverage_is_error,
                      int Number_line_per_tile, int Number_sample_per_tile,
                      int Number_tile_each_file, int Number_file) {
            return std::make_shared<UsgsDemData>(
                Dir, No_coverage_is_error, Number_line_per_tile,
                Number_sample_per_tile, Number_tile_each_file, Number_file);
          }),
          "Dir"_a, "No_coverage_is_error"_a = true,
          "Number_line_per_tile"_a = -1, "Number_sample_per_tile"_a = -1,
          "Number_tile_each_file"_a = 4, "Number_file"_a = 4);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<UsgsDemData>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::UsgsDem");
    nb::class_<UsgsDem, DemMapInfo> c(m, "UsgsDem", doc());
    c.def(nb::new_([](const std::string& Dir, bool Outside_dem_is_error) {
            return std::make_shared<UsgsDem>(Dir, Outside_dem_is_error);
          }),
          "Dir"_a, "Outside_dem_is_error"_a = true);
    c.def(nb::new_([](const std::string& Dir, bool Outside_dem_is_error,
                      const std::shared_ptr<Datum>& D) {
            return std::make_shared<UsgsDem>(Dir, Outside_dem_is_error, D);
          }),
          "Dir"_a, "Outside_dem_is_error"_a, "D"_a.none());
    c.def("reset_number_file_read", &UsgsDem::reset_number_file_read,
          doc("reset_number_file_read"));
    c.def_prop_ro("directory_base",
                  nb::overload_cast<>(&UsgsDem::directory_base, nb::const_),
                  doc("directory_base"));
    c.def_prop_ro("number_file_read",
                  nb::overload_cast<>(&UsgsDem::number_file_read, nb::const_),
                  doc("number_file_read"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<UsgsDem>();
  }
}
