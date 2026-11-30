// Python bindings for ray_caster.h, raster_image.h, image_ground_connection.h (converted from ray_caster.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "ray_caster.h"
#include "raster_image.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_ray_caster(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RayCaster");
    nb::class_<RayCaster> c(m, "RayCaster", doc(), nb::dynamic_attr(),
                            nb::is_weak_referenceable());
    c.def("next_position", &RayCaster::next_position, doc("next_position"));
    c.def("shape", &RayCaster::shape, "I"_a, doc("shape"));
    c.def("next_radiance", &RayCaster::next_radiance, "Surface_rad"_a,
          "Fill_value"_a = 0.0, doc("next_radiance"));
    c.def_prop_ro("cartesian_fixed",
                  nb::overload_cast<>(&RayCaster::cartesian_fixed, nb::const_),
                  doc("cartesian_fixed"));
    c.def_prop_ro("start_position",
                  nb::overload_cast<>(&RayCaster::start_position, nb::const_),
                  doc("start_position"));
    c.def_prop_ro("start_sample",
                  nb::overload_cast<>(&RayCaster::start_sample, nb::const_),
                  doc("start_sample"));
    c.def_prop_ro("number_position",
                  nb::overload_cast<>(&RayCaster::number_position, nb::const_),
                  doc("number_position"));
    c.def_prop_ro("last_position",
                  nb::overload_cast<>(&RayCaster::last_position, nb::const_),
                  doc("last_position"));
    c.def_prop_ro("current_position",
                  nb::overload_cast<>(&RayCaster::current_position, nb::const_),
                  doc("current_position"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<RayCaster>();
  }
}
