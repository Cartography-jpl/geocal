// Python bindings for air_mspi_time_table.h, image_ground_connection.h (converted from air_mspi_time_table.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "air_mspi_time_table.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_air_mspi_time_table(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::AirMspiTimeTable");
    nb::class_<AirMspiTimeTable, MeasuredTimeTable> c(m, "AirMspiTimeTable",
                                                      doc());
    c.def(nb::new_([](const std::string& L1b1_file_name,
                      const std::string& Swath_to_use, int Min_l1b1_line,
                      int Max_l1b1_line) {
            return std::make_shared<AirMspiTimeTable>(
                L1b1_file_name, Swath_to_use, Min_l1b1_line, Max_l1b1_line);
          }),
          "L1b1_file_name"_a, "Swath_to_use"_a = "660-I", "Min_l1b1_line"_a = 0,
          "Max_l1b1_line"_a = -1);
    c.def_prop_ro(
        "l1b1_file_name",
        nb::overload_cast<>(&AirMspiTimeTable::l1b1_file_name, nb::const_),
        doc("l1b1_file_name"));
    c.def_prop_ro(
        "l1b1_granule_id",
        nb::overload_cast<>(&AirMspiTimeTable::l1b1_granule_id, nb::const_),
        doc("l1b1_granule_id"));
    c.def_prop_ro("l1b1_file",
                  nb::overload_cast<>(&AirMspiTimeTable::l1b1_file, nb::const_),
                  doc("l1b1_file"));
    c.def("row_index_to_use", &AirMspiTimeTable::row_index_to_use,
          "Row_index"_a, doc("row_index_to_use"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization_dir(c);
    cxx_python_rules_nb::register_type<AirMspiTimeTable>();
  }
}
