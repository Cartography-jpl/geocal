// Python bindings for orbit_quaternion_list_offset.h (converted from orbit_quaternion_list_offset.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "orbit_quaternion_list_offset.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_orbit_quaternion_list_offset(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::OrbitQuaternionListOffset");
    nb::class_<OrbitQuaternionListOffset, OrbitQuaternionList> c(
        m, "OrbitQuaternionListOffset", doc());
    c.def(nb::new_(
              [](const std::shared_ptr<OrbitQuaternionList>& Orbit_underlying,
                 const blitz::Array<double, 1>& Position_offset_sc_coordinate) {
                return std::make_shared<OrbitQuaternionListOffset>(
                    Orbit_underlying, Position_offset_sc_coordinate);
              }),
          "Orbit_underlying"_a, "Position_offset_sc_coordinate"_a);
    c.def_prop_ro("orbit_underlying",
                  nb::overload_cast<>(
                      &OrbitQuaternionListOffset::orbit_underlying, nb::const_),
                  doc("orbit_underlying"));
    c.def_prop_ro("position_offset_sc_coordinate",
                  nb::overload_cast<>(
                      &OrbitQuaternionListOffset::position_offset_sc_coordinate,
                      nb::const_),
                  doc("position_offset_sc_coordinate"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<OrbitQuaternionListOffset>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::OrbitScCoorOffset");
    nb::class_<OrbitScCoorOffset, Orbit> c(m, "OrbitScCoorOffset", doc());
    c.def(nb::new_(
              [](const std::shared_ptr<Orbit>& Orbit_underlying,
                 const blitz::Array<double, 1>& Position_offset_sc_coordinate) {
                return std::make_shared<OrbitScCoorOffset>(
                    Orbit_underlying, Position_offset_sc_coordinate);
              }),
          "Orbit_underlying"_a, "Position_offset_sc_coordinate"_a);
    c.def("orbit_data",
          nb::overload_cast<Time>(&OrbitScCoorOffset::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def("orbit_data",
          nb::overload_cast<const TimeWithDerivative&>(
              &OrbitScCoorOffset::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def_prop_ro(
        "orbit_underlying",
        nb::overload_cast<>(&OrbitScCoorOffset::orbit_underlying, nb::const_),
        doc("orbit_underlying"));
    c.def_prop_ro(
        "position_offset_sc_coordinate",
        nb::overload_cast<>(&OrbitScCoorOffset::position_offset_sc_coordinate,
                            nb::const_),
        doc("position_offset_sc_coordinate"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<OrbitScCoorOffset>();
  }
}
