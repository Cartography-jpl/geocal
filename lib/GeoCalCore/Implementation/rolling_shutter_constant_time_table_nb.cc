// Python bindings for rolling_shutter_constant_time_table.h (converted from rolling_shutter_constant_time_table.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rolling_shutter_constant_time_table.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rolling_shutter_constant_time_table(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::RollingShutterConstantTimeTable");
    nb::class_<RollingShutterConstantTimeTable, TimeTable> c(
        m, "RollingShutterConstantTimeTable", doc());
    c.def(nb::new_([](const Time& Min_time, const Time& Max_time,
                      double Time_space) {
            return std::make_shared<RollingShutterConstantTimeTable>(
                Min_time, Max_time, Time_space);
          }),
          "Min_time"_a, "Max_time"_a, "Time_space"_a = 40.8e-3);
    c.def("image_coordinate",
          &RollingShutterConstantTimeTable::image_coordinate, "T"_a, "F"_a,
          doc("image_coordinate"));
    c.def_prop_ro("time_space",
                  nb::overload_cast<>(
                      &RollingShutterConstantTimeTable::time_space, nb::const_),
                  doc("time_space"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RollingShutterConstantTimeTable>();
  }
}
