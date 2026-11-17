// Python bindings for aircraft_orbit_data.h (converted from aircraft_orbit_data.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "aircraft_orbit_data.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_aircraft_orbit_data(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::AircraftOrbitData");
    nb::class_<AircraftOrbitData, QuaternionOrbitData> c(m, "AircraftOrbitData",
                                                         doc());
    nb::enum_<AircraftOrbitData::VerticalDefinition>(c, "VerticalDefinition",
                                                     nb::is_arithmetic())
        .value("GEODETIC_VERTICAL", AircraftOrbitData::GEODETIC_VERTICAL)
        .value("GEOCENTRIC_VERTICAL", AircraftOrbitData::GEOCENTRIC_VERTICAL)
        .export_values();
    c.def(nb::new_([](const Time& Tm, const GroundCoordinate& Position,
                      const std::array<double, 3>& Vel_fixed, double Roll,
                      double Pitch, double Heading,
                      AircraftOrbitData::VerticalDefinition V) {
            return std::make_shared<AircraftOrbitData>(Tm, Position, Vel_fixed,
                                                       Roll, Pitch, Heading, V);
          }),
          "Tm"_a, "Position"_a, "Vel_fixed"_a, "Roll"_a, "Pitch"_a, "Heading"_a,
          "V"_a = AircraftOrbitData::GEODETIC_VERTICAL);
    c.def(nb::new_([](const Time& Tm, const GroundCoordinate& Position,
                      const Time& Tm2, const GroundCoordinate& Position2,
                      double Roll, double Pitch, double Heading,
                      AircraftOrbitData::VerticalDefinition V) {
            return std::make_shared<AircraftOrbitData>(
                Tm, Position, Tm2, Position2, Roll, Pitch, Heading, V);
          }),
          "Tm"_a, "Position"_a, "Tm2"_a, "Position2"_a, "Roll"_a, "Pitch"_a,
          "Heading"_a, "V"_a = AircraftOrbitData::GEODETIC_VERTICAL);
    c.def(nb::new_([](const QuaternionOrbitData& Od,
                      AircraftOrbitData::VerticalDefinition V) {
            return std::make_shared<AircraftOrbitData>(Od, V);
          }),
          "Od"_a, "V"_a = AircraftOrbitData::GEODETIC_VERTICAL);
    c.def_prop_ro(
        "local_north_to_ecr",
        nb::overload_cast<>(&AircraftOrbitData::local_north_to_ecr, nb::const_),
        doc("local_north_to_ecr"));
    c.def_prop_ro("body_to_local_north",
                  nb::overload_cast<>(&AircraftOrbitData::body_to_local_north,
                                      nb::const_),
                  doc("body_to_local_north"));
    c.def_prop_ro(
        "position_geodetic",
        nb::overload_cast<>(&AircraftOrbitData::position_geodetic, nb::const_),
        doc("position_geodetic"));
    c.def_prop_ro("roll",
                  nb::overload_cast<>(&AircraftOrbitData::roll, nb::const_),
                  doc("roll"));
    c.def_prop_ro("pitch",
                  nb::overload_cast<>(&AircraftOrbitData::pitch, nb::const_),
                  doc("pitch"));
    c.def_prop_ro("heading",
                  nb::overload_cast<>(&AircraftOrbitData::heading, nb::const_),
                  doc("heading"));
    c.def_prop_ro("vertical_definition",
                  nb::overload_cast<>(&AircraftOrbitData::vertical_definition,
                                      nb::const_),
                  doc("vertical_definition"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<AircraftOrbitData>();
  }
}
