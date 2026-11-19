// Python bindings for auto_derivative_before_blitz.h, geocal_autoderivative_quaternion.h (converted from geocal_quaternion.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "auto_derivative_before_blitz.h"
#include "geocal_autoderivative_quaternion.h"
#include <sstream>

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// The functions are templates over the element type (double or
// AutoDerivative<double>) taking const T&: each is bound with a lambda that
// calls the template, with the .i file's argument types.
void init_geocal_quaternion(nb::module_& m)
{
  {
    // boost::math::quaternion<AutoDerivative<double>>: a value class, as
    // Quaternion_double (swig_quaternion_nb.cc), with the same methods.
    using AD = AutoDerivative<double>;
    using Q = boost::math::quaternion<AD>;
    const auto doc = cxx_python_rules_nb::docs(
        "boost::math::quaternion<GeoCal::AutoDerivative<double>>");
    nb::class_<Q> c(m, "Quaternion_AutoDerivative_double", doc(),
                    nb::dynamic_attr(), nb::is_weak_referenceable());
    c.def(nb::init<const AD&, const AD&, const AD&, const AD&>(), "a"_a, "b"_a,
          "c"_a, "d"_a);
    c.def_prop_ro("R_component_1", &Q::R_component_1);
    c.def_prop_ro("R_component_2", &Q::R_component_2);
    c.def_prop_ro("R_component_3", &Q::R_component_3);
    c.def_prop_ro("R_component_4", &Q::R_component_4);
    c.def(
        "__add__", [](const Q& self, const AD& X) { return self + X; },
        nb::is_operator());
    c.def(
        "__add__", [](const Q& self, const Q& X) { return self + X; },
        nb::is_operator());
    c.def(
        "__sub__", [](const Q& self, const AD& X) { return self - X; },
        nb::is_operator());
    c.def(
        "__sub__", [](const Q& self, const Q& X) { return self - X; },
        nb::is_operator());
    c.def(
        "__mul__", [](const Q& self, const AD& X) { return self * X; },
        nb::is_operator());
    c.def(
        "__mul__", [](const Q& self, const Q& X) { return self * X; },
        nb::is_operator());
    c.def(
        "__truediv__", [](const Q& self, const AD& X) { return self / X; },
        nb::is_operator());
    c.def(
        "__truediv__", [](const Q& self, const Q& X) { return self / X; },
        nb::is_operator());
    c.def("__neg__", [](const Q& self) { return -self; }, nb::is_operator());
    c.def("conj", [](const Q& self) { return boost::math::conj(self); });
    // swig_quaternion.i's %extend: the rotation matrix (nested tuples of
    // AutoDerivative), and back.
    c.def("to_matrix",
          [](const Q& self) { return quaternion_to_matrix(self); });
    c.def_static(
        "from_matrix",
        [](const blitz::Array<AutoDerivative<double>, 2>& Mat) {
          return matrix_to_quaternion(Mat);
        },
        "Mat"_a);
    c.def("print_to_string", [](const Q& self) {
      std::ostringstream os;
      os << self;
      return os.str();
    });
    c.def("__str__", [](const Q& self) {
      return nb::str("Quaternion ({}, {}, {}, {})")
          .format(self.R_component_1(), self.R_component_2(),
                  self.R_component_3(), self.R_component_4());
    });
    cxx_python_rules_nb::pickle_init(
        c, 1,
        {"R_component_1", "R_component_2", "R_component_3", "R_component_4"});
  }
  m.def(
      "quat_rot_x", [](double A) { return quat_rot_x(A); }, "A"_a,
      cxx_python_rules_nb::doc("GeoCal::quat_rot_x"));
  m.def(
      "quat_rot_y", [](double A) { return quat_rot_y(A); }, "A"_a,
      cxx_python_rules_nb::doc("GeoCal::quat_rot_y"));
  m.def(
      "quat_rot_z", [](double A) { return quat_rot_z(A); }, "A"_a,
      cxx_python_rules_nb::doc("GeoCal::quat_rot_z"));
  m.def(
      "quat_rot",
      [](const std::string& Rot, double A1) { return quat_rot(Rot, A1); },
      "Rot"_a, "A1"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
  m.def(
      "quat_rot",
      [](const std::string& Rot, double A1, double A2) {
        return quat_rot(Rot, A1, A2);
      },
      "Rot"_a, "A1"_a, "A2"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
  m.def(
      "quat_rot",
      [](const std::string& Rot, double A1, double A2, double A3) {
        return quat_rot(Rot, A1, A2, A3);
      },
      "Rot"_a, "A1"_a, "A2"_a, "A3"_a,
      cxx_python_rules_nb::doc("GeoCal::quat_rot"));
  m.def(
      "quat_rot",
      [](const std::string& Rot, double A1, double A2, double A3, double A4) {
        return quat_rot(Rot, A1, A2, A3, A4);
      },
      "Rot"_a, "A1"_a, "A2"_a, "A3"_a, "A4"_a,
      cxx_python_rules_nb::doc("GeoCal::quat_rot"));
  m.def(
      "quat_rot",
      [](const std::string& Rot, double A1, double A2, double A3, double A4,
         double A5) { return quat_rot(Rot, A1, A2, A3, A4, A5); },
      "Rot"_a, "A1"_a, "A2"_a, "A3"_a, "A4"_a, "A5"_a,
      cxx_python_rules_nb::doc("GeoCal::quat_rot"));
  m.def(
      "quat_rot",
      [](const std::string& Rot, double A1, double A2, double A3, double A4,
         double A5,
         double A6) { return quat_rot(Rot, A1, A2, A3, A4, A5, A6); },
      "Rot"_a, "A1"_a, "A2"_a, "A3"_a, "A4"_a, "A5"_a, "A6"_a,
      cxx_python_rules_nb::doc("GeoCal::quat_rot"));
  m.def(
      "quat_rot",
      [](const std::string& Rot, double A1, double A2, double A3, double A4,
         double A5, double A6,
         double A7) { return quat_rot(Rot, A1, A2, A3, A4, A5, A6, A7); },
      "Rot"_a, "A1"_a, "A2"_a, "A3"_a, "A4"_a, "A5"_a, "A6"_a, "A7"_a,
      cxx_python_rules_nb::doc("GeoCal::quat_rot"));
  m.def(
      "quaternion_to_matrix",
      [](const boost::math::quaternion<double>& q) {
        return quaternion_to_matrix(q);
      },
      "q"_a, cxx_python_rules_nb::doc("GeoCal::quaternion_to_matrix"));
  m.def(
      "matrix_to_quaternion",
      [](const blitz::Array<double, 2>& M) { return matrix_to_quaternion(M); },
      "m"_a, cxx_python_rules_nb::doc("GeoCal::matrix_to_quaternion"));
  m.def(
      "quaternion_to_array",
      [](const boost::math::quaternion<double>& q) {
        return quaternion_to_array(q);
      },
      "q"_a, cxx_python_rules_nb::doc("GeoCal::quaternion_to_array"));
  m.def(
      "array_to_quaternion",
      [](const blitz::Array<double, 1>& M) { return array_to_quaternion(M); },
      "m"_a, cxx_python_rules_nb::doc("GeoCal::array_to_quaternion"));
  m.def(
      "quat_to_ypr",
      [](const boost::math::quaternion<double>& qin) {
        double out0{};
        double out1{};
        double out2{};
        quat_to_ypr(qin, out0, out1, out2);
        return nb::make_tuple(out0, out1, out2);
      },
      "qin"_a, cxx_python_rules_nb::doc("GeoCal::quat_to_ypr"));
  m.def(
      "quat_to_euler",
      [](const boost::math::quaternion<double>& qin) {
        double out0{};
        double out1{};
        double out2{};
        quat_to_euler(qin, out0, out1, out2);
        return nb::make_tuple(out0, out1, out2);
      },
      "qin"_a, cxx_python_rules_nb::doc("GeoCal::quat_to_euler"));
  m.def(
      "determine_quat_rot",
      [](const std::array<double, 3>& V1, const std::array<double, 3>& V2) {
        return determine_quat_rot(V1, V2);
      },
      "V1"_a, "V2"_a, cxx_python_rules_nb::doc("GeoCal::determine_quat_rot"));
  m.def(
      "quat_normalize",
      [](boost::math::quaternion<double>& Q) { return normalize(Q); }, "Q"_a,
      cxx_python_rules_nb::doc("GeoCal::normalize"));
  m.def(
      "quat_rot_x",
      [](const AutoDerivative<double>& A) { return quat_rot_x(A); }, "A"_a,
      cxx_python_rules_nb::doc("GeoCal::quat_rot_x"));
  m.def(
      "quat_rot_y",
      [](const AutoDerivative<double>& A) { return quat_rot_y(A); }, "A"_a,
      cxx_python_rules_nb::doc("GeoCal::quat_rot_y"));
  m.def(
      "quat_rot_z",
      [](const AutoDerivative<double>& A) { return quat_rot_z(A); }, "A"_a,
      cxx_python_rules_nb::doc("GeoCal::quat_rot_z"));
  m.def(
      "quat_rot",
      [](const std::string& Rot, const AutoDerivative<double>& A1) {
        return quat_rot(Rot, A1);
      },
      "Rot"_a, "A1"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
  m.def(
      "quat_rot",
      [](const std::string& Rot, const AutoDerivative<double>& A1,
         const AutoDerivative<double>& A2) { return quat_rot(Rot, A1, A2); },
      "Rot"_a, "A1"_a, "A2"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
  m.def(
      "quat_rot",
      [](const std::string& Rot, const AutoDerivative<double>& A1,
         const AutoDerivative<double>& A2, const AutoDerivative<double>& A3) {
        return quat_rot(Rot, A1, A2, A3);
      },
      "Rot"_a, "A1"_a, "A2"_a, "A3"_a,
      cxx_python_rules_nb::doc("GeoCal::quat_rot"));
  m.def(
      "quat_rot",
      [](const std::string& Rot, const AutoDerivative<double>& A1,
         const AutoDerivative<double>& A2, const AutoDerivative<double>& A3,
         const AutoDerivative<double>& A4) {
        return quat_rot(Rot, A1, A2, A3, A4);
      },
      "Rot"_a, "A1"_a, "A2"_a, "A3"_a, "A4"_a,
      cxx_python_rules_nb::doc("GeoCal::quat_rot"));
  m.def(
      "quat_rot",
      [](const std::string& Rot, const AutoDerivative<double>& A1,
         const AutoDerivative<double>& A2, const AutoDerivative<double>& A3,
         const AutoDerivative<double>& A4, const AutoDerivative<double>& A5) {
        return quat_rot(Rot, A1, A2, A3, A4, A5);
      },
      "Rot"_a, "A1"_a, "A2"_a, "A3"_a, "A4"_a, "A5"_a,
      cxx_python_rules_nb::doc("GeoCal::quat_rot"));
  m.def(
      "quat_rot",
      [](const std::string& Rot, const AutoDerivative<double>& A1,
         const AutoDerivative<double>& A2, const AutoDerivative<double>& A3,
         const AutoDerivative<double>& A4, const AutoDerivative<double>& A5,
         const AutoDerivative<double>& A6) {
        return quat_rot(Rot, A1, A2, A3, A4, A5, A6);
      },
      "Rot"_a, "A1"_a, "A2"_a, "A3"_a, "A4"_a, "A5"_a, "A6"_a,
      cxx_python_rules_nb::doc("GeoCal::quat_rot"));
  m.def(
      "quat_rot",
      [](const std::string& Rot, const AutoDerivative<double>& A1,
         const AutoDerivative<double>& A2, const AutoDerivative<double>& A3,
         const AutoDerivative<double>& A4, const AutoDerivative<double>& A5,
         const AutoDerivative<double>& A6, const AutoDerivative<double>& A7) {
        return quat_rot(Rot, A1, A2, A3, A4, A5, A6, A7);
      },
      "Rot"_a, "A1"_a, "A2"_a, "A3"_a, "A4"_a, "A5"_a, "A6"_a, "A7"_a,
      cxx_python_rules_nb::doc("GeoCal::quat_rot"));
  m.def(
      "quaternion_delta_angle",
      [](const boost::math::quaternion<double>& Q1,
         const boost::math::quaternion<double>& Q2) {
        return quaternion_delta_angle(Q1, Q2);
      },
      "Q1"_a, "Q2"_a,
      cxx_python_rules_nb::doc("GeoCal::quaternion_delta_angle"));
  m.def(
      "interpolate_quaternion_rotation",
      [](const boost::math::quaternion<double>& Q1,
         const boost::math::quaternion<double>& Q2, const double& toffset,
         double tspace) {
        return interpolate_quaternion_rotation(Q1, Q2, toffset, tspace);
      },
      "Q1"_a, "Q2"_a, "toffset"_a, "tspace"_a,
      cxx_python_rules_nb::doc("GeoCal::interpolate_quaternion_rotation"));
}
