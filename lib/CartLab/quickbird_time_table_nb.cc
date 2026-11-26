// Python bindings for quickbird_time_table.h (converted from quickbird_time_table.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "quickbird_time_table.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_quickbird_time_table(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::QuickBirdTimeTable");
    // min_line, max_line, min_time, max_time: the TimeTable properties
    // (the .i declares them as methods too; a method can't replace an
    // inherited property, and SWIG's python saw the property as well).
    nb::class_<QuickBirdTimeTable, TimeTable> c(m, "QuickBirdTimeTable", doc());
    c.def(nb::new_([](const std::string& Fname) {
            return std::make_shared<QuickBirdTimeTable>(Fname);
          }),
          "Fname"_a);
    c.def("file_name", &QuickBirdTimeTable::file_name, doc("file_name"));
    c.def("resolved_file_name", &QuickBirdTimeTable::resolved_file_name,
          doc("resolved_file_name"));
    c.def("image_coordinate", &QuickBirdTimeTable::image_coordinate, "T"_a,
          "F"_a, doc("image_coordinate"));
    // time(Ic) is TimeTable's binding, which returns (Time,
    // FrameCoordinate) and calls this class's override. Binding the C++
    // function here, with its results as arguments, hid it (Phase 10
    // finding 17).
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<QuickBirdTimeTable>();
  }
}
