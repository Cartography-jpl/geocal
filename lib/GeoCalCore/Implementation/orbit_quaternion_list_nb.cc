// Python bindings for orbit_quaternion_list.h (converted from orbit_quaternion_list.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "orbit_quaternion_list.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_orbit_quaternion_list(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::OrbitQuaternionList");
    nb::class_<OrbitQuaternionList, Orbit> c(m, "OrbitQuaternionList", doc());
    c.def(
        nb::new_(
            [](const std::vector<std::shared_ptr<QuaternionOrbitData>>& Data) {
              return std::make_shared<OrbitQuaternionList>(Data);
            }),
        "Data"_a);
    c.def("orbit_data",
          nb::overload_cast<Time>(&OrbitQuaternionList::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def("orbit_data",
          nb::overload_cast<const TimeWithDerivative&>(
              &OrbitQuaternionList::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def("quaternion_orbit_data_i",
          &OrbitQuaternionList::quaternion_orbit_data_i, "I"_a,
          doc("quaternion_orbit_data_i"));
    c.def("_v_set_min_time", &OrbitQuaternionList::set_min_time, "T"_a,
          doc("set_min_time"));
    c.def("_v_set_max_time", &OrbitQuaternionList::set_max_time, "T"_a,
          doc("set_max_time"));
    c.def_prop_ro("quaternion_orbit_data",
                  nb::overload_cast<>(
                      &OrbitQuaternionList::quaternion_orbit_data, nb::const_),
                  doc("quaternion_orbit_data"));
    c.def_prop_ro(
        "quaternion_orbit_data_time",
        nb::overload_cast<>(&OrbitQuaternionList::quaternion_orbit_data_time,
                            nb::const_),
        doc("quaternion_orbit_data_time"));
    c.def_prop_ro(
        "quaternion_orbit_data_size",
        nb::overload_cast<>(&OrbitQuaternionList::quaternion_orbit_data_size,
                            nb::const_),
        doc("quaternion_orbit_data_size"));
    cxx_python_rules_nb::printable(c);
    // HAND CONVERT: %pythoncode
    //   @property
    //   def min_time(self):
    //     return self._v_min_time()
    //
    //   @min_time.setter
    //   def min_time(self, value):
    //     self._v_set_min_time(value)
    //
    //   @property
    //   def max_time(self):
    //     return self._v_max_time()
    //
    //   @max_time.setter
    //   def max_time(self, value):
    //     self._v_set_max_time(value)
    //
    //   def quaternion_orbit_data_gen(self):
    //     '''Generator version of quaternion_orbit_data'''
    //     for i in range(self.quaternion_orbit_data_size):
    //         yield self.quaternion_orbit_data_i(i)
    //
    cxx_python_rules_nb::register_type<OrbitQuaternionList>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::OrbitListCache");
    nb::class_<OrbitListCache, OrbitQuaternionList> c(m, "OrbitListCache",
                                                      doc());
    c.def(nb::new_([](const std::shared_ptr<Orbit>& Orbit_underlying,
                      const std::shared_ptr<TimeTable>& Tt, double Sample) {
            return std::make_shared<OrbitListCache>(Orbit_underlying, Tt,
                                                    Sample);
          }),
          "Orbit_underlying"_a, "Tt"_a, "Sample"_a = 0.0);
    c.def_prop_ro(
        "orbit_underlying",
        nb::overload_cast<>(&OrbitListCache::orbit_underlying, nb::const_),
        doc("orbit_underlying"));
    c.def_prop_ro("time_table",
                  nb::overload_cast<>(&OrbitListCache::time_table, nb::const_),
                  doc("time_table"));
    c.def_prop_ro("sample",
                  nb::overload_cast<>(&OrbitListCache::sample, nb::const_),
                  doc("sample"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<OrbitListCache>();
  }
}
