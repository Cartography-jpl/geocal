// Python bindings for surface_image_to_image_match.h, image_ground_connection.h (converted from surface_image_to_image_match.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "surface_image_to_image_match.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_surface_image_to_image_match(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::SurfaceImageToImageMatch");
    nb::class_<SurfaceImageToImageMatch, ImageToImageMatch> c(
        m, "SurfaceImageToImageMatch", doc());
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc1,
                      const std::shared_ptr<ImageGroundConnection>& Igc2,
                      const MapInfo& Map_info,
                      const std::shared_ptr<ImageMatcher>& Matcher,
                      int Grid_spacing) {
            return std::make_shared<SurfaceImageToImageMatch>(
                Igc1, Igc2, Map_info, Matcher, Grid_spacing);
          }),
          "Igc1"_a, "Igc2"_a, "Map_info"_a, "Matcher"_a, "Grid_spacing"_a = 1);
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc1,
                      const std::shared_ptr<RasterImage>& Surface_image1,
                      const std::shared_ptr<ImageGroundConnection>& Igc2,
                      const std::shared_ptr<RasterImage>& Surface_image2,
                      const std::shared_ptr<ImageMatcher>& Matcher) {
            return std::make_shared<SurfaceImageToImageMatch>(
                Igc1, Surface_image1, Igc2, Surface_image2, Matcher);
          }),
          "Igc1"_a, "Surface_image1"_a, "Igc2"_a, "Surface_image2"_a,
          "Matcher"_a);
    c.def(
        "match",
        [](const SurfaceImageToImageMatch& self, const ImageCoordinate& Ic1) {
          ImageCoordinate out0{};
          double out1{};
          double out2{};
          bool out3{};
          int out4{};
          self.match(Ic1, out0, out1, out2, out3, &out4);
          return nb::make_tuple(out0, out1, out2, out3, out4);
        },
        "Ic1"_a, doc("match"));
    c.def(
        "match_surf",
        [](const SurfaceImageToImageMatch& self, const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          ImageCoordinate out1{};
          double out2{};
          double out3{};
          bool out4{};
          int out5{};
          self.match_surf(Gc, out0, out1, out2, out3, out4, &out5);
          return nb::make_tuple(out0, out1, out2, out3, out4, out5);
        },
        "Gc"_a, doc("match_surf"));
    c.def_prop_ro(
        "image_ground_connection1",
        nb::overload_cast<>(&SurfaceImageToImageMatch::image_ground_connection1,
                            nb::const_),
        doc("image_ground_connection1"));
    c.def_prop_ro(
        "image_ground_connection2",
        nb::overload_cast<>(&SurfaceImageToImageMatch::image_ground_connection2,
                            nb::const_),
        doc("image_ground_connection2"));
    c.def_prop_ro(
        "matcher",
        nb::overload_cast<>(&SurfaceImageToImageMatch::matcher, nb::const_),
        doc("matcher"));
    c.def_prop_ro(
        "map_project_on_demand",
        nb::overload_cast<>(&SurfaceImageToImageMatch::map_project_on_demand,
                            nb::const_),
        doc("map_project_on_demand"));
    c.def_prop_ro("surface_image1",
                  nb::overload_cast<>(&SurfaceImageToImageMatch::surface_image1,
                                      nb::const_),
                  doc("surface_image1"));
    c.def_prop_ro("surface_image2",
                  nb::overload_cast<>(&SurfaceImageToImageMatch::surface_image2,
                                      nb::const_),
                  doc("surface_image2"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SurfaceImageToImageMatch>();
  }
}
