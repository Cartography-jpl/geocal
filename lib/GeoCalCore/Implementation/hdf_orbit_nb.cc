// Python bindings for hdf_orbit.h, eci_tod.h (converted from hdf_orbit.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "hdf_orbit.h"
#include "eci_tod.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_hdf_orbit(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs(
        "GeoCal::HdfOrbit<GeoCal::EciTod, TimeAcsCreator>");
    nb::class_<HdfOrbit<EciTod, TimeAcsCreator>,
               OrbitArray<EciTod, TimeAcsCreator>>
        c(m, "HdfOrbit_EciTod_TimeAcs", doc());
    c.def(nb::new_([](const std::string& Fname, const std::string& Base_group,
                      const std::string& Eph_time, const std::string& Eph_pos,
                      const std::string& Eph_vel, const std::string& Att_time,
                      const std::string& Att_quat,
                      bool Att_from_sc_to_ref_frame) {
            return std::make_shared<HdfOrbit<EciTod, TimeAcsCreator>>(
                Fname, Base_group, Eph_time, Eph_pos, Eph_vel, Att_time,
                Att_quat, Att_from_sc_to_ref_frame);
          }),
          "Fname"_a, "Base_group"_a = "Orbit", "Eph_time"_a = "/Ephemeris/Time",
          "Eph_pos"_a = "/Ephemeris/Position",
          "Eph_vel"_a = "/Ephemeris/Velocity", "Att_time"_a = "/Attitude/Time",
          "Att_quat"_a = "/Attitude/Quaternion",
          "Att_from_sc_to_ref_frame"_a = true);
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(
                      &HdfOrbit<EciTod, TimeAcsCreator>::file_name, nb::const_),
                  doc("file_name"));
    c.def_prop_ro("resolved_file_name",
                  &HdfOrbit<EciTod, TimeAcsCreator>::resolved_file_name,
                  doc("resolved_file_name"));
    c.def_prop_ro(
        "base_group",
        nb::overload_cast<>(&HdfOrbit<EciTod, TimeAcsCreator>::base_group,
                            nb::const_),
        doc("base_group"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<HdfOrbit<EciTod, TimeAcsCreator>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs(
        "GeoCal::HdfOrbit<GeoCal::Eci, TimePgsCreator>");
    nb::class_<HdfOrbit<Eci, TimePgsCreator>, OrbitArray<Eci, TimePgsCreator>>
        c(m, "HdfOrbit_Eci_TimePgs", doc());
    c.def(nb::new_([](const std::string& Fname, const std::string& Base_group,
                      const std::string& Eph_time, const std::string& Eph_pos,
                      const std::string& Eph_vel, const std::string& Att_time,
                      const std::string& Att_quat,
                      bool Att_from_sc_to_ref_frame) {
            return std::make_shared<HdfOrbit<Eci, TimePgsCreator>>(
                Fname, Base_group, Eph_time, Eph_pos, Eph_vel, Att_time,
                Att_quat, Att_from_sc_to_ref_frame);
          }),
          "Fname"_a, "Base_group"_a = "Orbit", "Eph_time"_a = "/Ephemeris/Time",
          "Eph_pos"_a = "/Ephemeris/Position",
          "Eph_vel"_a = "/Ephemeris/Velocity", "Att_time"_a = "/Attitude/Time",
          "Att_quat"_a = "/Attitude/Quaternion",
          "Att_from_sc_to_ref_frame"_a = true);
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(&HdfOrbit<Eci, TimePgsCreator>::file_name,
                                      nb::const_),
                  doc("file_name"));
    c.def_prop_ro("resolved_file_name",
                  &HdfOrbit<Eci, TimePgsCreator>::resolved_file_name,
                  doc("resolved_file_name"));
    c.def_prop_ro("base_group",
                  nb::overload_cast<>(
                      &HdfOrbit<Eci, TimePgsCreator>::base_group, nb::const_),
                  doc("base_group"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<HdfOrbit<Eci, TimePgsCreator>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs(
        "GeoCal::HdfOrbit<GeoCal::Eci, TimeJ2000Creator>");
    nb::class_<HdfOrbit<Eci, TimeJ2000Creator>,
               OrbitArray<Eci, TimeJ2000Creator>>
        c(m, "HdfOrbit_Eci_TimeJ2000", doc());
    c.def(nb::new_([](const std::string& Fname, const std::string& Base_group,
                      const std::string& Eph_time, const std::string& Eph_pos,
                      const std::string& Eph_vel, const std::string& Att_time,
                      const std::string& Att_quat,
                      bool Att_from_sc_to_ref_frame) {
            return std::make_shared<HdfOrbit<Eci, TimeJ2000Creator>>(
                Fname, Base_group, Eph_time, Eph_pos, Eph_vel, Att_time,
                Att_quat, Att_from_sc_to_ref_frame);
          }),
          "Fname"_a, "Base_group"_a = "Orbit", "Eph_time"_a = "/Ephemeris/Time",
          "Eph_pos"_a = "/Ephemeris/Position",
          "Eph_vel"_a = "/Ephemeris/Velocity", "Att_time"_a = "/Attitude/Time",
          "Att_quat"_a = "/Attitude/Quaternion",
          "Att_from_sc_to_ref_frame"_a = true);
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(
                      &HdfOrbit<Eci, TimeJ2000Creator>::file_name, nb::const_),
                  doc("file_name"));
    c.def_prop_ro("resolved_file_name",
                  &HdfOrbit<Eci, TimeJ2000Creator>::resolved_file_name,
                  doc("resolved_file_name"));
    c.def_prop_ro("base_group",
                  nb::overload_cast<>(
                      &HdfOrbit<Eci, TimeJ2000Creator>::base_group, nb::const_),
                  doc("base_group"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<HdfOrbit<Eci, TimeJ2000Creator>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs(
        "GeoCal::HdfOrbit<GeoCal::EciTod, TimeJ2000Creator>");
    nb::class_<HdfOrbit<EciTod, TimeJ2000Creator>,
               OrbitArray<EciTod, TimeJ2000Creator>>
        c(m, "HdfOrbit_EciTod_TimeJ2000", doc());
    c.def(nb::new_([](const std::string& Fname, const std::string& Base_group,
                      const std::string& Eph_time, const std::string& Eph_pos,
                      const std::string& Eph_vel, const std::string& Att_time,
                      const std::string& Att_quat,
                      bool Att_from_sc_to_ref_frame) {
            return std::make_shared<HdfOrbit<EciTod, TimeJ2000Creator>>(
                Fname, Base_group, Eph_time, Eph_pos, Eph_vel, Att_time,
                Att_quat, Att_from_sc_to_ref_frame);
          }),
          "Fname"_a, "Base_group"_a = "Orbit", "Eph_time"_a = "/Ephemeris/Time",
          "Eph_pos"_a = "/Ephemeris/Position",
          "Eph_vel"_a = "/Ephemeris/Velocity", "Att_time"_a = "/Attitude/Time",
          "Att_quat"_a = "/Attitude/Quaternion",
          "Att_from_sc_to_ref_frame"_a = true);
    c.def_prop_ro(
        "file_name",
        nb::overload_cast<>(&HdfOrbit<EciTod, TimeJ2000Creator>::file_name,
                            nb::const_),
        doc("file_name"));
    c.def_prop_ro("resolved_file_name",
                  &HdfOrbit<EciTod, TimeJ2000Creator>::resolved_file_name,
                  doc("resolved_file_name"));
    c.def_prop_ro(
        "base_group",
        nb::overload_cast<>(&HdfOrbit<EciTod, TimeJ2000Creator>::base_group,
                            nb::const_),
        doc("base_group"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<HdfOrbit<EciTod, TimeJ2000Creator>>();
  }
}
