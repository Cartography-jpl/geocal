// Python bindings for ray_caster_resampler.h, image_ground_connection.h (converted from ray_caster_resampler.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "ray_caster_resampler.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_ray_caster_resampler(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RayCasterResampler");
    nb::class_<RayCasterResampler> c(m, "RayCasterResampler", doc(),
                                     nb::dynamic_attr(),
                                     nb::is_weak_referenceable());
    c.def(nb::new_([](const std::shared_ptr<RayCaster>& Ray_caster,
                      const std::shared_ptr<MapInfo>& Map_info) {
            return std::make_shared<RayCasterResampler>(Ray_caster, Map_info);
          }),
          "Ray_caster"_a, "Map_info"_a);
    c.def("ray_cast_step", &RayCasterResampler::ray_cast_step, "Ray_cast_res"_a,
          "Number_task"_a = 1, nb::call_guard<nb::gil_scoped_release>(),
          doc("ray_cast_step"));
    c.def("final_rad_step", &RayCasterResampler::final_rad_step, "Input_img"_a,
          "Ray_cast_res"_a, "Rad_res"_a, "Scratch_count"_a,
          doc("final_rad_step"));
    c.def("final_rad_step_double", &RayCasterResampler::final_rad_step_double,
          "Input_img"_a, "Ray_cast_res"_a, "Rad_res"_a, "Scratch_count"_a,
          doc("final_rad_step_double"));
    c.def_prop_ro(
        "ray_caster",
        nb::overload_cast<>(&RayCasterResampler::ray_caster, nb::const_),
        doc("ray_caster"));
    c.def_prop_ro(
        "map_info",
        nb::overload_cast<>(&RayCasterResampler::map_info, nb::const_),
        doc("map_info"));
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RayCasterResampler>();
  }
}
