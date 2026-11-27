// Python bindings for srtm_dem.h, image_ground_connection.h (converted from srtm_dem.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "srtm_dem.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_srtm_dem(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SrtmDemData");
    nb::class_<SrtmDemData, VicarCartLabMultifile> c(m, "SrtmDemData", doc());
    c.def(nb::new_([](const std::string& Dir, bool No_coverage_is_error,
                      int Number_line_per_tile, int Number_sample_per_tile,
                      int Number_tile_each_file, int Number_file,
                      bool Favor_memory_mapped, bool Force_area_pixel) {
            return std::make_shared<SrtmDemData>(
                Dir, No_coverage_is_error, Number_line_per_tile,
                Number_sample_per_tile, Number_tile_each_file, Number_file,
                Favor_memory_mapped, Force_area_pixel);
          }),
          "Dir"_a, "No_coverage_is_error"_a = true,
          "Number_line_per_tile"_a = -1, "Number_sample_per_tile"_a = -1,
          "Number_tile_each_file"_a = 4, "Number_file"_a = 4,
          "Favor_memory_mapped"_a = true, "Force_area_pixel"_a = true);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SrtmDemData>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SrtmLwmData");
    nb::class_<SrtmLwmData, VicarCartLabMultifile> c(m, "SrtmLwmData", doc());
    c.def(nb::new_([](const std::string& Dir, bool No_coverage_is_error,
                      int Number_line_per_tile, int Number_sample_per_tile,
                      int Number_tile_each_file, int Number_file,
                      bool Favor_memory_mapped, bool Force_area_pixel) {
            return std::make_shared<SrtmLwmData>(
                Dir, No_coverage_is_error, Number_line_per_tile,
                Number_sample_per_tile, Number_tile_each_file, Number_file,
                Favor_memory_mapped, Force_area_pixel);
          }),
          "Dir"_a, "No_coverage_is_error"_a = true,
          "Number_line_per_tile"_a = -1, "Number_sample_per_tile"_a = -1,
          "Number_tile_each_file"_a = 4, "Number_file"_a = 4,
          "Favor_memory_mapped"_a = true, "Force_area_pixel"_a = true);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SrtmLwmData>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SrtmDem");
    nb::class_<SrtmDem, DemMapInfo> c(m, "SrtmDem", doc());
    c.def(nb::new_([](const std::string& Dirbase, bool Outside_dem_is_error,
                      const std::shared_ptr<Datum>& D) {
            return std::make_shared<SrtmDem>(
                Dirbase, Outside_dem_is_error,
                D ? D : std::make_shared<DatumGeoid96>());
          }),
          "Dirbase"_a = "", "Outside_dem_is_error"_a = true,
          // D None: a DatumGeoid96 made for the object (a default value
          // made here would be made at import, which needs AFIDS_VDEV_DATA).
          "D"_a.none() = nb::none());
    c.def("elevation", &SrtmDem::elevation, "Y_index"_a, "X_index"_a,
          doc("elevation"));
    c.def_prop_ro("directory_base",
                  nb::overload_cast<>(&SrtmDem::directory_base, nb::const_),
                  doc("directory_base"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SrtmDem>();
  }
}
