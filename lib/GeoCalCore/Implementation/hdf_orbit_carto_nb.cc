// Python bindings for hdf_orbit.h, eci_tod.h, eci_tod_burl.h (converted from hdf_orbit_carto.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "hdf_orbit.h"
#include "eci_tod.h"
#include "eci_tod_burl.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_hdf_orbit_carto(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs(
        "GeoCal::OrbitArray<GeoCal::EciTodBurl, TimeAcsCreator>");
    nb::class_<OrbitArray<EciTodBurl, TimeAcsCreator>, OrbitQuaternionList> c(
        m, "OrbitArray_EciTodBurl_TimeAcs", doc());
    c.def(nb::new_([](const blitz::Array<double, 1>& Eph_time,
                      const blitz::Array<double, 2>& Eph_pos,
                      const blitz::Array<double, 2>& Eph_vel,
                      const blitz::Array<double, 1>& Att_time,
                      const blitz::Array<double, 2>& Att_quat,
                      bool Att_from_sc_to_ref_frame, bool Serialize_data) {
            return std::make_shared<OrbitArray<EciTodBurl, TimeAcsCreator>>(
                Eph_time, Eph_pos, Eph_vel, Att_time, Att_quat,
                Att_from_sc_to_ref_frame, Serialize_data);
          }),
          "Eph_time"_a, "Eph_pos"_a, "Eph_vel"_a, "Att_time"_a, "Att_quat"_a,
          "Att_from_sc_to_ref_frame"_a = true, "Serialize_data"_a = true);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<
        OrbitArray<EciTodBurl, TimeAcsCreator>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs(
        "GeoCal::HdfOrbit<GeoCal::EciTodBurl, TimeAcsCreator>");
    nb::class_<HdfOrbit<EciTodBurl, TimeAcsCreator>,
               OrbitArray<EciTodBurl, TimeAcsCreator>>
        c(m, "HdfOrbit_EciTodBurl_TimeAcs", doc());
    c.def(nb::new_([](const std::string& Fname, const std::string& Base_group,
                      const std::string& Eph_time, const std::string& Eph_pos,
                      const std::string& Eph_vel, const std::string& Att_time,
                      const std::string& Att_quat,
                      bool Att_from_sc_to_ref_frame) {
            return std::make_shared<HdfOrbit<EciTodBurl, TimeAcsCreator>>(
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
        nb::overload_cast<>(&HdfOrbit<EciTodBurl, TimeAcsCreator>::file_name,
                            nb::const_),
        doc("file_name"));
    c.def_prop_ro(
        "base_group",
        nb::overload_cast<>(&HdfOrbit<EciTodBurl, TimeAcsCreator>::base_group,
                            nb::const_),
        doc("base_group"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<HdfOrbit<EciTodBurl, TimeAcsCreator>>();
  }
}
