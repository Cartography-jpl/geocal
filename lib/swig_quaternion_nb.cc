// Python bindings for boost::math::quaternion<double> (Quaternion_double),
// written by hand in place of the converter's output for swig_quaternion.i
// (a class template of Boost's, with SWIG %extend and %pythoncode). Under
// SWIG the class had only python 2's __div__ (triage #69).
//
// The quaternion is a value class, not a GenericObject: bound with a plain
// constructor, and pickled with its four components.
#include "geocal_nb_opaque.h"
#include "geocal_quaternion.h"
#include <sstream>

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_swig_quaternion(nb::module_& m)
{
  using Q = boost::math::quaternion<double>;
  const auto doc = cxx_python_rules_nb::docs("boost::math::quaternion<double>");
  nb::class_<Q> c(m, "Quaternion_double", doc(), nb::dynamic_attr(),
                  nb::is_weak_referenceable());
  cxx_python_rules_nb::unhashable(c);
  c.def(nb::init<double, double, double, double>(), "a"_a, "b"_a, "c"_a, "d"_a);
  c.def_prop_ro("R_component_1", &Q::R_component_1);
  c.def_prop_ro("R_component_2", &Q::R_component_2);
  c.def_prop_ro("R_component_3", &Q::R_component_3);
  c.def_prop_ro("R_component_4", &Q::R_component_4);
  c.def(
      "__add__", [](const Q& self, double X) { return self + X; },
      nb::is_operator());
  c.def(
      "__add__", [](const Q& self, const Q& X) { return self + X; },
      nb::is_operator());
  c.def(
      "__radd__", [](const Q& self, double X) { return X + self; },
      nb::is_operator());
  c.def(
      "__sub__", [](const Q& self, double X) { return self - X; },
      nb::is_operator());
  c.def(
      "__sub__", [](const Q& self, const Q& X) { return self - X; },
      nb::is_operator());
  c.def(
      "__rsub__", [](const Q& self, double X) { return X - self; },
      nb::is_operator());
  c.def(
      "__mul__", [](const Q& self, double X) { return self * X; },
      nb::is_operator());
  c.def(
      "__mul__", [](const Q& self, const Q& X) { return self * X; },
      nb::is_operator());
  c.def(
      "__rmul__", [](const Q& self, double X) { return X * self; },
      nb::is_operator());
  c.def(
      "__truediv__", [](const Q& self, double X) { return self / X; },
      nb::is_operator());
  c.def(
      "__truediv__", [](const Q& self, const Q& X) { return self / X; },
      nb::is_operator());
  c.def("__neg__", [](const Q& self) { return -self; }, nb::is_operator());
  c.def("__abs__", [](const Q& self) { return boost::math::abs(self); });
  c.def(
      "__eq__", [](const Q& self, const Q& X) { return self == X; },
      nb::is_operator());
  c.def("conj", [](const Q& self) { return boost::math::conj(self); });
  c.def("to_matrix", [](const Q& self) { return quaternion_to_matrix(self); });
  c.def_static(
      "from_matrix",
      [](const blitz::Array<double, 2>& Mat) {
        return matrix_to_quaternion(Mat);
      },
      "Mat"_a);
  c.def("print_to_string", [](const Q& self) {
    std::ostringstream os;
    os << self;
    return os.str();
  });
  // As SWIG's (python) __str__: python's formatting of the numbers.
  c.def("__str__", [](const Q& self) {
    return nb::str("Quaternion ({}, {}, {}, {})")
        .format(self.R_component_1(), self.R_component_2(),
                self.R_component_3(), self.R_component_4());
  });
  cxx_python_rules_nb::pickle_init(
      c, 1,
      {"R_component_1", "R_component_2", "R_component_3", "R_component_4"});
  m.def(
      "Quaternion_double_abs", [](const Q& X) { return boost::math::abs(X); },
      "X"_a);
}
