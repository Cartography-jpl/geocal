// Python bindings for air_mspi_l1b1.h, image_ground_connection.h (converted from air_mspi_l1b1.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "air_mspi_l1b1.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_air_mspi_l1b1(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::AirMspiL1b1File");
    nb::class_<AirMspiL1b1File> c(m, "AirMspiL1b1File", doc(),
                                  nb::dynamic_attr(),
                                  nb::is_weak_referenceable());
    c.def(
        nb::new_([](const std::string& Fname, const std::string& Swath_to_use,
                    int Min_l1b1_line, int Max_l1b1_line, int Tile_number_line,
                    int Tile_number_sample, unsigned int Number_tile) {
          return std::make_shared<AirMspiL1b1File>(
              Fname, Swath_to_use, Min_l1b1_line, Max_l1b1_line,
              Tile_number_line, Tile_number_sample, Number_tile);
        }),
        "Fname"_a, "Swath_to_use"_a = "660-I", "Min_l1b1_line"_a = 0,
        "Max_l1b1_line"_a = -1, "Tile_number_line"_a = -1,
        "Tile_number_sample"_a = -1, "Number_tile"_a = 4);
    c.def("field_names", &AirMspiL1b1File::field_names, "Row_index"_a,
          doc("field_names"));
    c.def("field_name", &AirMspiL1b1File::field_name, "Row_index"_a,
          doc("field_name"));
    c.def_prop_ro("field_to_use", &AirMspiL1b1File::field_to_use,
                  doc("field_to_use"));
    c.def("wavelength", &AirMspiL1b1File::wavelength, "Row_index"_a,
          doc("wavelength"));
    c.def("polarization_angle", &AirMspiL1b1File::polarization_angle,
          "Row_index"_a, doc("polarization_angle"));
    c.def("swath_name",
          nb::overload_cast<int>(&AirMspiL1b1File::swath_name, nb::const_),
          "Row_index"_a, doc("swath_name"));
    c.def("row_index_to_row_number",
          nb::overload_cast<int>(&AirMspiL1b1File::row_index_to_row_number,
                                 nb::const_),
          "Row_index"_a, doc("row_index_to_row_number"));
    c.def("row_number_to_row_index", &AirMspiL1b1File::row_number_to_row_index,
          "Row_number"_a, doc("row_number_to_row_index"));
    c.def_prop_ro(
        "number_row_index",
        nb::overload_cast<>(&AirMspiL1b1File::number_row_index, nb::const_),
        doc("number_row_index"));
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(&AirMspiL1b1File::file_name, nb::const_),
                  doc("file_name"));
    c.def_prop_ro("resolved_file_name", &AirMspiL1b1File::resolved_file_name,
                  doc("resolved_file_name"));
    c.def_prop_ro(
        "swath_to_use",
        nb::overload_cast<>(&AirMspiL1b1File::swath_to_use, nb::const_),
        doc("swath_to_use"));
    c.def_prop_ro(
        "row_index_to_use",
        nb::overload_cast<>(&AirMspiL1b1File::row_index_to_use, nb::const_),
        doc("row_index_to_use"));
    c.def_prop_ro(
        "row_number_to_use",
        nb::overload_cast<>(&AirMspiL1b1File::row_number_to_use, nb::const_),
        doc("row_number_to_use"));
    c.def_prop_ro("granule_id",
                  nb::overload_cast<>(&AirMspiL1b1File::granule_id, nb::const_),
                  doc("granule_id"));
    c.def_prop_ro("time",
                  nb::overload_cast<>(&AirMspiL1b1File::time, nb::const_),
                  doc("time"));
    cxx_python_rules_nb::pickle_serialization_dir(c);
    cxx_python_rules_nb::register_type<AirMspiL1b1File>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::AirMspiL1b1");
    nb::class_<AirMspiL1b1, RasterImageTiledFile> c(m, "AirMspiL1b1", doc());
    c.def(nb::new_([](const std::string& Fname, const std::string& Swath_to_use,
                      int Tile_number_line, int Tile_number_sample,
                      unsigned int Number_tile) {
            return std::make_shared<AirMspiL1b1>(
                Fname, Swath_to_use, Tile_number_line, Tile_number_sample,
                Number_tile);
          }),
          "Fname"_a, "Swath_to_use"_a = "660-I", "Tile_number_line"_a = -1,
          "Tile_number_sample"_a = -1, "Number_tile"_a = 4);
    c.def(nb::new_([](const std::shared_ptr<AirMspiL1b1File>& L1b1_file,
                      int Tile_number_line, int Tile_number_sample,
                      unsigned int Number_tile) {
            return std::make_shared<AirMspiL1b1>(
                L1b1_file, Tile_number_line, Tile_number_sample, Number_tile);
          }),
          "L1b1_file"_a, "Tile_number_line"_a = -1, "Tile_number_sample"_a = -1,
          "Number_tile"_a = 4);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization_dir(c);
    cxx_python_rules_nb::register_type<AirMspiL1b1>();
  }
}
