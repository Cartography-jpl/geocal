// Python bindings for geocal_time.h, quickbird_camera.h (converted from quickbird_camera.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_time.h"
#include "quickbird_camera.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_quickbird_camera(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::QuickBirdCamera");
    nb::class_<QuickBirdCamera, QuaternionCamera> c(m, "QuickBirdCamera",
                                                    doc());
    c.def(nb::new_([]() { return std::make_shared<QuickBirdCamera>(); }));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<QuickBirdCamera>();
  }
}
