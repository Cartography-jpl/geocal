// Python bindings for copernicus_dem.h, image_ground_connection.h (converted from copernicus_dem.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "copernicus_dem.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_copernicus_dem(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::CopernicusDemData");
    nb::class_<CopernicusDemData, GdalCartLabMultifile> c(
        m, "CopernicusDemData", doc());
    c.def(nb::new_([](const std::string& Dir, bool No_coverage_is_error,
                      int Number_line_per_tile, int Number_sample_per_tile,
                      int Number_tile_each_file, int Number_file) {
            return std::make_shared<CopernicusDemData>(
                Dir, No_coverage_is_error, Number_line_per_tile,
                Number_sample_per_tile, Number_tile_each_file, Number_file);
          }),
          "Dir"_a, "No_coverage_is_error"_a = true,
          "Number_line_per_tile"_a = -1, "Number_sample_per_tile"_a = -1,
          "Number_tile_each_file"_a = 4, "Number_file"_a = 4);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CopernicusDemData>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::CopernicusLwmData");
    nb::class_<CopernicusLwmData, GdalCartLabMultifile> c(
        m, "CopernicusLwmData", doc());
    c.attr("LAND") = static_cast<int>(CopernicusLwmData::LAND);
    c.attr("OCEAN") = static_cast<int>(CopernicusLwmData::OCEAN);
    c.attr("MIN_LAKE_DROUGHT") =
        static_cast<int>(CopernicusLwmData::MIN_LAKE_DROUGHT);
    c.attr("ADD_LAKE_DROUGHT") =
        static_cast<int>(CopernicusLwmData::ADD_LAKE_DROUGHT);
    c.attr("MIN_RIVER_DROUGHT") =
        static_cast<int>(CopernicusLwmData::MIN_RIVER_DROUGHT);
    c.attr("ADD_RIVER_DROUGHT") =
        static_cast<int>(CopernicusLwmData::ADD_RIVER_DROUGHT);
    c.attr("PERM_LAKE") = static_cast<int>(CopernicusLwmData::PERM_LAKE);
    c.attr("MOSTLY_PERM_LAKE") =
        static_cast<int>(CopernicusLwmData::MOSTLY_PERM_LAKE);
    c.attr("SEASONAL_FLOOD") =
        static_cast<int>(CopernicusLwmData::SEASONAL_FLOOD);
    c.attr("EPHEMERAL_FLOOD") =
        static_cast<int>(CopernicusLwmData::EPHEMERAL_FLOOD);
    c.def(nb::new_([](const std::string& Dir, bool No_coverage_is_error,
                      int Number_line_per_tile, int Number_sample_per_tile,
                      int Number_tile_each_file, int Number_file) {
            return std::make_shared<CopernicusLwmData>(
                Dir, No_coverage_is_error, Number_line_per_tile,
                Number_sample_per_tile, Number_tile_each_file, Number_file);
          }),
          "Dir"_a, "No_coverage_is_error"_a = true,
          "Number_line_per_tile"_a = -1, "Number_sample_per_tile"_a = -1,
          "Number_tile_each_file"_a = 4, "Number_file"_a = 4);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CopernicusLwmData>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::CopernicusDem");
    nb::class_<CopernicusDem, DemMapInfo> c(m, "CopernicusDem", doc());
    c.def(nb::new_([](const std::string& Dirbase, bool Outside_dem_is_error,
                      const std::shared_ptr<Datum>& D) {
            return std::make_shared<CopernicusDem>(
                Dirbase, Outside_dem_is_error,
                D ? D : std::make_shared<DatumGeoid96>());
          }),
          "Dirbase"_a = "", "Outside_dem_is_error"_a = true,
          // D None: a DatumGeoid96 made for the object (a default value
          // made here would be made at import, which needs AFIDS_VDEV_DATA).
          "D"_a.none() = nb::none());
    c.def("elevation", &CopernicusDem::elevation, "Y_index"_a, "X_index"_a,
          doc("elevation"));
    c.def_prop_ro(
        "directory_base",
        nb::overload_cast<>(&CopernicusDem::directory_base, nb::const_),
        doc("directory_base"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CopernicusDem>();
  }
}
