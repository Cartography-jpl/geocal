// Python bindings for geocal_time.h, argus_camera.h (converted from argus_camera.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_time.h"
#include "argus_camera.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_argus_camera(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ArgusCamera");
    nb::class_<ArgusCamera, QuaternionCamera> c(m, "ArgusCamera", doc());
    c.def(nb::new_(
              [](double Yaw, double Pitch, double Roll, double Focal_length) {
                return std::make_shared<ArgusCamera>(Yaw, Pitch, Roll,
                                                     Focal_length);
              }),
          "Yaw"_a = 0, "Pitch"_a = 0, "Roll"_a = 0, "Focal_length"_a = 400);
    c.def("number_line", &ArgusCamera::number_line, "Band"_a,
          doc("number_line"));
    c.def("number_sample", &ArgusCamera::number_sample, "Band"_a,
          doc("number_sample"));
    c.def_prop_ro("roll", nb::overload_cast<>(&ArgusCamera::roll, nb::const_),
                  doc("roll"));
    c.def_prop_ro("pitch", nb::overload_cast<>(&ArgusCamera::pitch, nb::const_),
                  doc("pitch"));
    c.def_prop_ro("yaw", nb::overload_cast<>(&ArgusCamera::yaw, nb::const_),
                  doc("yaw"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ArgusCamera>();
  }
}
