// Python bindings for geocal_time.h, galileo_camera.h (converted from galileo_camera.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_time.h"
#include "galileo_camera.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_galileo_camera(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GalileoCamera");
    nb::class_<GalileoCamera, QuaternionCamera> c(m, "GalileoCamera", doc());
    c.def(nb::new_([]() { return std::make_shared<GalileoCamera>(); }));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<GalileoCamera>();
  }
}
