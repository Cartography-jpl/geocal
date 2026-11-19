// Python bindings for ray_intersect.h (converted from ray_intersect.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "ray_intersect.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_ray_intersect(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RayIntersect");
    nb::class_<RayIntersect> c(m, "RayIntersect", doc(), nb::dynamic_attr(),
                               nb::is_weak_referenceable());
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc1,
                      const std::shared_ptr<ImageGroundConnection>& Igc2) {
            return std::make_shared<RayIntersect>(Igc1, Igc2);
          }),
          "Igc1"_a, "Igc2"_a);
    c.def_static(
        "two_look_vector_intersect",
        [](const CartesianFixed& P1, const CartesianFixedLookVector& L1,
           const CartesianFixed& P2, const CartesianFixedLookVector& L2) {
          std::shared_ptr<CartesianFixed> out0{};
          double out1{};
          RayIntersect::two_look_vector_intersect(P1, L1, P2, L2, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "P1"_a, "L1"_a, "P2"_a, "L2"_a, doc("two_look_vector_intersect"));
    c.def(
        "two_ray_intersect",
        [](RayIntersect& self, const ImageCoordinate& Ic1,
           const ImageCoordinate& Ic2) {
          std::shared_ptr<CartesianFixed> out0{};
          double out1{};
          self.two_ray_intersect(Ic1, Ic2, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Ic1"_a, "Ic2"_a, doc("two_ray_intersect"));
    c.def_prop_ro("image_ground_connection1",
                  nb::overload_cast<>(&RayIntersect::image_ground_connection1,
                                      nb::const_),
                  doc("image_ground_connection1"));
    c.def_prop_ro("image_ground_connection2",
                  nb::overload_cast<>(&RayIntersect::image_ground_connection2,
                                      nb::const_),
                  doc("image_ground_connection2"));
    cxx_python_rules_nb::pickle_init(
        c, 1, {"image_ground_connection1", "image_ground_connection2"});
    cxx_python_rules_nb::register_type<RayIntersect>();
  }
}
