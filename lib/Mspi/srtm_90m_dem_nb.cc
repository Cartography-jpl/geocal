// Python bindings for srtm_90m_dem.h, image_ground_connection.h (converted from srtm_90m_dem.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "srtm_90m_dem.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_srtm_90m_dem(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Srtm90mData");
    nb::class_<Srtm90mData, GdalCartLabMultifile> c(m, "Srtm90mData", doc());
    c.attr("FILL_VALUE") = static_cast<int>(Srtm90mData::FILL_VALUE);
    c.def(nb::new_([](const std::string& Dir, bool No_coverage_is_error,
                      int Number_line_per_tile, int Number_sample_per_tile,
                      int Number_tile_each_file, int Number_file) {
            return std::make_shared<Srtm90mData>(
                Dir, No_coverage_is_error, Number_line_per_tile,
                Number_sample_per_tile, Number_tile_each_file, Number_file);
          }),
          "Dir"_a, "No_coverage_is_error"_a = true,
          "Number_line_per_tile"_a = -1, "Number_sample_per_tile"_a = -1,
          "Number_tile_each_file"_a = 4, "Number_file"_a = 4);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Srtm90mData>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Srtm90mDem");
    nb::class_<Srtm90mDem, DemMapInfo> c(m, "Srtm90mDem", doc());
    c.def(nb::new_([](const std::string& Dir, bool Outside_dem_is_error) {
            return std::make_shared<Srtm90mDem>(Dir, Outside_dem_is_error);
          }),
          "Dir"_a, "Outside_dem_is_error"_a = true);
    c.def(nb::new_([](const std::string& Dir, bool Outside_dem_is_error,
                      const std::shared_ptr<Datum>& D) {
            return std::make_shared<Srtm90mDem>(Dir, Outside_dem_is_error, D);
          }),
          "Dir"_a, "Outside_dem_is_error"_a, "D"_a.none());
    c.def("reset_number_file_read", &Srtm90mDem::reset_number_file_read,
          doc("reset_number_file_read"));
    c.def_prop_ro("directory_base",
                  nb::overload_cast<>(&Srtm90mDem::directory_base, nb::const_),
                  doc("directory_base"));
    c.def_prop_ro(
        "number_file_read",
        nb::overload_cast<>(&Srtm90mDem::number_file_read, nb::const_),
        doc("number_file_read"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Srtm90mDem>();
  }
}
