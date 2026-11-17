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
    nb::class_<QuickBirdTimeTable, TimeTable> c(m, "QuickBirdTimeTable", doc());
    c.def(nb::new_([](const std::string & Fname) { return std::make_shared<QuickBirdTimeTable>(Fname); }), "Fname"_a);
    c.def("file_name", &QuickBirdTimeTable::file_name, doc("file_name"));
    c.def("image_coordinate", &QuickBirdTimeTable::image_coordinate, "T"_a, "F"_a, doc("image_coordinate"));
    c.def("time", &QuickBirdTimeTable::time, "Ic"_a, "T"_a, "F"_a, doc("time"));
    c.def("min_line", &QuickBirdTimeTable::min_line, doc("min_line"));
    c.def("max_line", &QuickBirdTimeTable::max_line, doc("max_line"));
    c.def("min_time", &QuickBirdTimeTable::min_time, doc("min_time"));
    c.def("max_time", &QuickBirdTimeTable::max_time, doc("max_time"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<QuickBirdTimeTable>();
  }
}
