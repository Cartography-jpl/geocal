// Python bindings for auto_derivative_before_blitz.h, geocal_autoderivative_quaternion.h (converted from geocal_quaternion.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "auto_derivative_before_blitz.h"
#include "geocal_autoderivative_quaternion.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// HAND CONVERT: %template(Quaternion_AutoDerivative_double) boost::math::quaternion<AutoDerivative<double>>: not a class template of these .i files; bind it, or use a caster
void init_geocal_quaternion(nb::module_& m)
{
    m.def("quat_rot_x", nb::overload_cast<double>(&quat_rot_x), "A"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot_x"));
    m.def("quat_rot_y", nb::overload_cast<double>(&quat_rot_y), "A"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot_y"));
    m.def("quat_rot_z", nb::overload_cast<double>(&quat_rot_z), "A"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot_z"));
    m.def("quat_rot", nb::overload_cast<const std::string &, double>(&quat_rot), "Rot"_a, "A1"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
    m.def("quat_rot", nb::overload_cast<const std::string &, double, double>(&quat_rot), "Rot"_a, "A1"_a, "A2"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
    m.def("quat_rot", nb::overload_cast<const std::string &, double, double, double>(&quat_rot), "Rot"_a, "A1"_a, "A2"_a, "A3"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
    m.def("quat_rot", nb::overload_cast<const std::string &, double, double, double, double>(&quat_rot), "Rot"_a, "A1"_a, "A2"_a, "A3"_a, "A4"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
    m.def("quat_rot", nb::overload_cast<const std::string &, double, double, double, double, double>(&quat_rot), "Rot"_a, "A1"_a, "A2"_a, "A3"_a, "A4"_a, "A5"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
    m.def("quat_rot", nb::overload_cast<const std::string &, double, double, double, double, double, double>(&quat_rot), "Rot"_a, "A1"_a, "A2"_a, "A3"_a, "A4"_a, "A5"_a, "A6"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
    m.def("quat_rot", nb::overload_cast<const std::string &, double, double, double, double, double, double, double>(&quat_rot), "Rot"_a, "A1"_a, "A2"_a, "A3"_a, "A4"_a, "A5"_a, "A6"_a, "A7"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
    m.def("quaternion_to_matrix", &quaternion_to_matrix, "q"_a, cxx_python_rules_nb::doc("GeoCal::quaternion_to_matrix"));
    m.def("matrix_to_quaternion", nb::overload_cast<const blitz::Array<double, 2> &>(&matrix_to_quaternion), "m"_a, cxx_python_rules_nb::doc("GeoCal::matrix_to_quaternion"));
    m.def("quaternion_to_array", &quaternion_to_array, "q"_a, cxx_python_rules_nb::doc("GeoCal::quaternion_to_array"));
    m.def("array_to_quaternion", &array_to_quaternion, "m"_a, cxx_python_rules_nb::doc("GeoCal::array_to_quaternion"));
    m.def("quat_to_ypr", [](const boost::math::quaternion<double> & qin) { double out0{}; double out1{}; double out2{}; quat_to_ypr(qin, out0, out1, out2); return nb::make_tuple(out0, out1, out2); }, "qin"_a, cxx_python_rules_nb::doc("GeoCal::quat_to_ypr"));
    m.def("quat_to_euler", [](const boost::math::quaternion<double> & qin) { double out0{}; double out1{}; double out2{}; quat_to_euler(qin, out0, out1, out2); return nb::make_tuple(out0, out1, out2); }, "qin"_a, cxx_python_rules_nb::doc("GeoCal::quat_to_euler"));
    m.def("determine_quat_rot", &determine_quat_rot, "V1"_a, "V2"_a, cxx_python_rules_nb::doc("GeoCal::determine_quat_rot"));
    m.def("quat_normalize", nb::overload_cast<boost::math::quaternion<double> &>(&normalize), "Q"_a, cxx_python_rules_nb::doc("GeoCal::normalize"));
    m.def("quat_rot_x", nb::overload_cast<const AutoDerivative<double> &>(&quat_rot_x), "A"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot_x"));
    m.def("quat_rot_y", nb::overload_cast<const AutoDerivative<double> &>(&quat_rot_y), "A"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot_y"));
    m.def("quat_rot_z", nb::overload_cast<const AutoDerivative<double> &>(&quat_rot_z), "A"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot_z"));
    m.def("quat_rot", nb::overload_cast<const std::string &, const AutoDerivative<double> &>(&quat_rot), "Rot"_a, "A1"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
    m.def("quat_rot", nb::overload_cast<const std::string &, const AutoDerivative<double> &, const AutoDerivative<double> &>(&quat_rot), "Rot"_a, "A1"_a, "A2"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
    m.def("quat_rot", nb::overload_cast<const std::string &, const AutoDerivative<double> &, const AutoDerivative<double> &, const AutoDerivative<double> &>(&quat_rot), "Rot"_a, "A1"_a, "A2"_a, "A3"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
    m.def("quat_rot", nb::overload_cast<const std::string &, const AutoDerivative<double> &, const AutoDerivative<double> &, const AutoDerivative<double> &, const AutoDerivative<double> &>(&quat_rot), "Rot"_a, "A1"_a, "A2"_a, "A3"_a, "A4"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
    m.def("quat_rot", nb::overload_cast<const std::string &, const AutoDerivative<double> &, const AutoDerivative<double> &, const AutoDerivative<double> &, const AutoDerivative<double> &, const AutoDerivative<double> &>(&quat_rot), "Rot"_a, "A1"_a, "A2"_a, "A3"_a, "A4"_a, "A5"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
    m.def("quat_rot", nb::overload_cast<const std::string &, const AutoDerivative<double> &, const AutoDerivative<double> &, const AutoDerivative<double> &, const AutoDerivative<double> &, const AutoDerivative<double> &, const AutoDerivative<double> &>(&quat_rot), "Rot"_a, "A1"_a, "A2"_a, "A3"_a, "A4"_a, "A5"_a, "A6"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
    m.def("quat_rot", nb::overload_cast<const std::string &, const AutoDerivative<double> &, const AutoDerivative<double> &, const AutoDerivative<double> &, const AutoDerivative<double> &, const AutoDerivative<double> &, const AutoDerivative<double> &, const AutoDerivative<double> &>(&quat_rot), "Rot"_a, "A1"_a, "A2"_a, "A3"_a, "A4"_a, "A5"_a, "A6"_a, "A7"_a, cxx_python_rules_nb::doc("GeoCal::quat_rot"));
    m.def("quaternion_delta_angle", &quaternion_delta_angle, "Q1"_a, "Q2"_a, cxx_python_rules_nb::doc("GeoCal::quaternion_delta_angle"));
    m.def("interpolate_quaternion_rotation", nb::overload_cast<const boost::math::quaternion<double> &, const boost::math::quaternion<double> &, const double &, double>(&interpolate_quaternion_rotation), "Q1"_a, "Q2"_a, "toffset"_a, "tspace"_a, cxx_python_rules_nb::doc("GeoCal::interpolate_quaternion_rotation"));
}
