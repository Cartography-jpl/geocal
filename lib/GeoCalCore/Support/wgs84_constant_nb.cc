// Python bindings for wgs84_constant.h (converted from wgs84_constant.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "wgs84_constant.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// By hand: the .i file only %include-s the header, which the converter
// doesn't read. Module level constants, as SWIG had them.
void init_wgs84_constant(nb::module_& m)
{
  m.attr("wgs84_a") = Constant::wgs84_a;
  m.attr("wgs84_b") = Constant::wgs84_b;
  m.attr("wgs84_esq") = Constant::wgs84_esq;
}
