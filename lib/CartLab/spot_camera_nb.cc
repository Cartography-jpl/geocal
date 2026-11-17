// Python bindings for geocal_time.h, spot_camera.h (converted from spot_camera.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_time.h"
#include "spot_camera.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_spot_camera(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SpotCamera");
    nb::class_<SpotCamera, Camera> c(m, "SpotCamera", doc());
    c.def(nb::new_([](const std::vector<double>& Psi_x,
                      const std::vector<double>& Psi_y) {
            return std::make_shared<SpotCamera>(Psi_x, Psi_y);
          }),
          "Psi_x"_a, "Psi_y"_a);
    c.def("number_line", &SpotCamera::number_line, "Band"_a,
          doc("number_line"));
    c.def("number_sample", &SpotCamera::number_sample, "Band"_a,
          doc("number_sample"));
    c.def("frame_coordinate", &SpotCamera::frame_coordinate, "Sl"_a, "Band"_a,
          doc("frame_coordinate"));
    c.def("frame_coordinate_with_derivative",
          &SpotCamera::frame_coordinate_with_derivative, "Sl"_a, "Band"_a,
          doc("frame_coordinate_with_derivative"));
    c.def("sc_look_vector", &SpotCamera::sc_look_vector, "F"_a, "Band"_a,
          doc("sc_look_vector"));
    c.def("sc_look_vector_with_derivative",
          &SpotCamera::sc_look_vector_with_derivative, "F"_a, "Band"_a,
          doc("sc_look_vector_with_derivative"));
    c.def_prop_ro("psi_x", nb::overload_cast<>(&SpotCamera::psi_x, nb::const_),
                  doc("psi_x"));
    c.def_prop_ro("psi_y", nb::overload_cast<>(&SpotCamera::psi_y, nb::const_),
                  doc("psi_y"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SpotCamera>();
  }
}
