// Python bindings for memory_dem.h (converted from memory_dem.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "memory_dem.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_memory_dem(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MemoryDem");
    nb::class_<MemoryDem, DemMapInfo> c(m, "MemoryDem", doc());
    c.def(nb::new_([](const std::shared_ptr<Datum>& D, const MapInfo& M,
                      bool Outside_dem_is_error) {
            return std::make_shared<MemoryDem>(D, M, Outside_dem_is_error);
          }),
          "D"_a, "M"_a, "Outside_dem_is_error"_a = false);
    c.def("elevation",
          nb::overload_cast<int, int>(&MemoryDem::elevation, nb::const_),
          "Y_index"_a, "X_index"_a, doc("elevation"));
    c.def("elevation_data_copy",
          nb::overload_cast<>(&MemoryDem::elevation_data_copy, nb::const_),
          doc("elevation_data_copy"));
    c.def("set_elevation_data", &MemoryDem::set_elevation_data, "V"_a,
          doc("set_elevation_data"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // HAND CONVERT: %pythoncode
    //   @property
    //   def elevation_data(self):
    //       return self.elevation_data_copy()
    //
    //   @elevation_data.setter
    //   def elevation_data(self, value):
    //       self.set_elevation_data(value)
    //
    cxx_python_rules_nb::register_type<MemoryDem>();
  }
}
