// Python bindings for constant.h (converted from constant.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "constant.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// By hand: the .i file only %include-s the header, which the converter
// doesn't read. Module level constants, as SWIG had them.
void init_constant(nb::module_& m)
{
  m.attr("pi") = Constant::pi;
  m.attr("deg_to_rad") = Constant::deg_to_rad;
  m.attr("rad_to_deg") = Constant::rad_to_deg;
  m.attr("arcsecond_to_rad") = Constant::arcsecond_to_rad;
  m.attr("rad_to_arcsecond") = Constant::rad_to_arcsecond;
  m.attr("speed_of_light") = Constant::speed_of_light;
}
