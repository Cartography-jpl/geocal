// Python bindings for trex_dem.h, image_ground_connection.h (converted from trex_dem.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "trex_dem.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_trex_dem(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::TrexDemData");
    nb::class_<TrexDemData, VicarCartLabMultifile> c(m, "TrexDemData", doc());
    c.def(nb::new_([](const std::string& Dir, bool No_coverage_is_error,
                      int Number_line_per_tile, int Number_sample_per_tile,
                      int Number_tile_each_file, int Number_file,
                      bool Favor_memory_mapped) {
            return std::make_shared<TrexDemData>(
                Dir, No_coverage_is_error, Number_line_per_tile,
                Number_sample_per_tile, Number_tile_each_file, Number_file,
                Favor_memory_mapped);
          }),
          "Dir"_a, "No_coverage_is_error"_a = true,
          "Number_line_per_tile"_a = -1, "Number_sample_per_tile"_a = -1,
          "Number_tile_each_file"_a = 4, "Number_file"_a = 4,
          "Favor_memory_mapped"_a = true);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<TrexDemData>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GdalTrexDemData");
    nb::class_<GdalTrexDemData, GdalCartLabMultifile> c(m, "GdalTrexDemData",
                                                        doc());
    c.def(nb::new_([](const std::string& Dir, bool No_coverage_is_error,
                      int Number_line_per_tile, int Number_sample_per_tile,
                      int Number_tile_each_file, int Number_file) {
            return std::make_shared<GdalTrexDemData>(
                Dir, No_coverage_is_error, Number_line_per_tile,
                Number_sample_per_tile, Number_tile_each_file, Number_file);
          }),
          "Dir"_a, "No_coverage_is_error"_a = true,
          "Number_line_per_tile"_a = -1, "Number_sample_per_tile"_a = -1,
          "Number_tile_each_file"_a = 4, "Number_file"_a = 4);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<GdalTrexDemData>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::TrexLwmData");
    nb::class_<TrexLwmData, VicarCartLabMultifile> c(m, "TrexLwmData", doc());
    c.attr("OCEAN") = static_cast<int>(TrexLwmData::OCEAN);
    c.attr("COSTLINE") = static_cast<int>(TrexLwmData::COSTLINE);
    c.attr("LAND") = static_cast<int>(TrexLwmData::LAND);
    c.attr("PERMANENT_INLAND_WATER") =
        static_cast<int>(TrexLwmData::PERMANENT_INLAND_WATER);
    c.attr("TRANSITIONAL_INLAND_WATER") =
        static_cast<int>(TrexLwmData::TRANSITIONAL_INLAND_WATER);
    c.attr("SEASONAL_INLAND_WATER") =
        static_cast<int>(TrexLwmData::SEASONAL_INLAND_WATER);
    c.attr("EPHEMERAL_INLAND_WATER") =
        static_cast<int>(TrexLwmData::EPHEMERAL_INLAND_WATER);
    c.def(nb::new_([](const std::string& Dir, bool No_coverage_is_error,
                      int Number_line_per_tile, int Number_sample_per_tile,
                      int Number_tile_each_file, int Number_file,
                      bool Favor_memory_mapped) {
            return std::make_shared<TrexLwmData>(
                Dir, No_coverage_is_error, Number_line_per_tile,
                Number_sample_per_tile, Number_tile_each_file, Number_file,
                Favor_memory_mapped);
          }),
          "Dir"_a = "", "No_coverage_is_error"_a = true,
          "Number_line_per_tile"_a = -1, "Number_sample_per_tile"_a = -1,
          "Number_tile_each_file"_a = 4, "Number_file"_a = 4,
          "Favor_memory_mapped"_a = true);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<TrexLwmData>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::TrexDem");
    nb::class_<TrexDem, DemMapInfo> c(m, "TrexDem", doc());
    c.def(nb::new_([](const std::string& Dirbase, bool Outside_dem_is_error,
                      const std::shared_ptr<Datum>& D) {
            return std::make_shared<TrexDem>(
                Dirbase, Outside_dem_is_error,
                D ? D : std::make_shared<DatumGeoid96>());
          }),
          "Dirbase"_a = "", "Outside_dem_is_error"_a = true,
          // D None: a DatumGeoid96 made for the object (a default value
          // made here would be made at import, which needs AFIDS_VDEV_DATA).
          "D"_a.none() = nb::none());
    c.def("elevation", &TrexDem::elevation, "Y_index"_a, "X_index"_a,
          doc("elevation"));
    c.def_prop_ro("directory_base",
                  nb::overload_cast<>(&TrexDem::directory_base, nb::const_),
                  doc("directory_base"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<TrexDem>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GdalTrexDem");
    nb::class_<GdalTrexDem, DemMapInfo> c(m, "GdalTrexDem", doc());
    c.def(nb::new_([](const std::string& Dirbase, bool Outside_dem_is_error,
                      const std::shared_ptr<Datum>& D) {
            return std::make_shared<GdalTrexDem>(
                Dirbase, Outside_dem_is_error,
                D ? D : std::make_shared<DatumGeoid96>());
          }),
          "Dirbase"_a = "", "Outside_dem_is_error"_a = true,
          // D None: a DatumGeoid96 made for the object (a default value
          // made here would be made at import, which needs AFIDS_VDEV_DATA).
          "D"_a.none() = nb::none());
    c.def("elevation", &GdalTrexDem::elevation, "Y_index"_a, "X_index"_a,
          doc("elevation"));
    c.def_prop_ro("directory_base",
                  nb::overload_cast<>(&GdalTrexDem::directory_base, nb::const_),
                  doc("directory_base"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<GdalTrexDem>();
  }
}
