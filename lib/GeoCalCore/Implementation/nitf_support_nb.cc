// Python bindings for geocal_autoderivative_quaternion.h, nitf_support.h (converted from nitf_support.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_autoderivative_quaternion.h"
#include "nitf_support.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_nitf_support(nb::module_& m)
{
  m.def("nitf_to_quaternion", &nitf_to_quaternion<double>, "Data"_a,
        cxx_python_rules_nb::doc("GeoCal::nitf_to_quaternion"));
  m.def(
      "quaternion_to_nitf",
      static_cast<blitz::Array<double, 1> (*)(
          const boost::math::quaternion<double>&)>(&quaternion_to_nitf<double>),
      "Q"_a, cxx_python_rules_nb::doc("GeoCal::quaternion_to_nitf"));
  m.def(
      "quaternion_to_nitf",
      static_cast<blitz::Array<double, 1> (*)(const blitz::Array<double, 1>&)>(
          &quaternion_to_nitf<double>),
      "Q"_a, cxx_python_rules_nb::doc("GeoCal::quaternion_to_nitf"));
  m.def(
      "quaternion_to_nitf",
      static_cast<blitz::Array<double, 2> (*)(const blitz::Array<double, 2>&)>(
          &quaternion_to_nitf<double>),
      "Q"_a, cxx_python_rules_nb::doc("GeoCal::quaternion_to_nitf"));
}
