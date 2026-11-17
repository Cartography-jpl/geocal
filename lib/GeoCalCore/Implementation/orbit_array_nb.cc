// Python bindings for orbit_array.h, eci_tod.h (converted from orbit_array.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "orbit_array.h"
#include "eci_tod.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_orbit_array(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs(
        "GeoCal::OrbitArray<GeoCal::EciTod, TimeAcsCreator>");
    nb::class_<OrbitArray<EciTod, TimeAcsCreator>, OrbitQuaternionList> c(
        m, "OrbitArray_EciTod_TimeAcs", doc());
    c.def(nb::new_([](const blitz::Array<double, 1>& Eph_time,
                      const blitz::Array<double, 2>& Eph_pos,
                      const blitz::Array<double, 2>& Eph_vel,
                      const blitz::Array<double, 1>& Att_time,
                      const blitz::Array<double, 2>& Att_quat,
                      bool Att_from_sc_to_ref_frame, bool Serialize_data) {
            return std::make_shared<OrbitArray<EciTod, TimeAcsCreator>>(
                Eph_time, Eph_pos, Eph_vel, Att_time, Att_quat,
                Att_from_sc_to_ref_frame, Serialize_data);
          }),
          "Eph_time"_a, "Eph_pos"_a, "Eph_vel"_a, "Att_time"_a, "Att_quat"_a,
          "Att_from_sc_to_ref_frame"_a = true, "Serialize_data"_a = true);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<OrbitArray<EciTod, TimeAcsCreator>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs(
        "GeoCal::OrbitArray<GeoCal::Eci, TimePgsCreator>");
    nb::class_<OrbitArray<Eci, TimePgsCreator>, OrbitQuaternionList> c(
        m, "OrbitArray_Eci_TimePgs", doc());
    // A python class derives from this with an __init__ of its own
    // (geocal.DprepOrbit): constructed in __init__, not nb::new_.
    c.def(
        "__init__",
        [](OrbitArray<Eci, TimePgsCreator>* self,
           const blitz::Array<double, 1>& Eph_time,
           const blitz::Array<double, 2>& Eph_pos,
           const blitz::Array<double, 2>& Eph_vel,
           const blitz::Array<double, 1>& Att_time,
           const blitz::Array<double, 2>& Att_quat,
           bool Att_from_sc_to_ref_frame, bool Serialize_data) {
          new(self) OrbitArray<Eci, TimePgsCreator>(
              Eph_time, Eph_pos, Eph_vel, Att_time, Att_quat,
              Att_from_sc_to_ref_frame, Serialize_data);
        },
        "Eph_time"_a, "Eph_pos"_a, "Eph_vel"_a, "Att_time"_a, "Att_quat"_a,
        "Att_from_sc_to_ref_frame"_a = true, "Serialize_data"_a = true);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<OrbitArray<Eci, TimePgsCreator>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs(
        "GeoCal::OrbitArray<GeoCal::Eci, TimeJ2000Creator>");
    nb::class_<OrbitArray<Eci, TimeJ2000Creator>, OrbitQuaternionList> c(
        m, "OrbitArray_Eci_TimeJ2000", doc());
    c.def(nb::new_([](const blitz::Array<double, 1>& Eph_time,
                      const blitz::Array<double, 2>& Eph_pos,
                      const blitz::Array<double, 2>& Eph_vel,
                      const blitz::Array<double, 1>& Att_time,
                      const blitz::Array<double, 2>& Att_quat,
                      bool Att_from_sc_to_ref_frame, bool Serialize_data) {
            return std::make_shared<OrbitArray<Eci, TimeJ2000Creator>>(
                Eph_time, Eph_pos, Eph_vel, Att_time, Att_quat,
                Att_from_sc_to_ref_frame, Serialize_data);
          }),
          "Eph_time"_a, "Eph_pos"_a, "Eph_vel"_a, "Att_time"_a, "Att_quat"_a,
          "Att_from_sc_to_ref_frame"_a = true, "Serialize_data"_a = true);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<OrbitArray<Eci, TimeJ2000Creator>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs(
        "GeoCal::OrbitArray<GeoCal::EciTod, TimeJ2000Creator>");
    nb::class_<OrbitArray<EciTod, TimeJ2000Creator>, OrbitQuaternionList> c(
        m, "OrbitArray_EciTod_TimeJ2000", doc());
    c.def(nb::new_([](const blitz::Array<double, 1>& Eph_time,
                      const blitz::Array<double, 2>& Eph_pos,
                      const blitz::Array<double, 2>& Eph_vel,
                      const blitz::Array<double, 1>& Att_time,
                      const blitz::Array<double, 2>& Att_quat,
                      bool Att_from_sc_to_ref_frame, bool Serialize_data) {
            return std::make_shared<OrbitArray<EciTod, TimeJ2000Creator>>(
                Eph_time, Eph_pos, Eph_vel, Att_time, Att_quat,
                Att_from_sc_to_ref_frame, Serialize_data);
          }),
          "Eph_time"_a, "Eph_pos"_a, "Eph_vel"_a, "Att_time"_a, "Att_quat"_a,
          "Att_from_sc_to_ref_frame"_a = true, "Serialize_data"_a = true);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<OrbitArray<EciTod, TimeJ2000Creator>>();
  }
}
