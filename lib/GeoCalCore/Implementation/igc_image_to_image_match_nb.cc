// Python bindings for igc_image_to_image_match.h, image_ground_connection.h (converted from igc_image_to_image_match.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "igc_image_to_image_match.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_igc_image_to_image_match(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::IgcImageToImageMatch");
    nb::class_<IgcImageToImageMatch, ImageToImageMatch> c(
        m, "IgcImageToImageMatch", doc());
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc1,
                      const std::shared_ptr<ImageGroundConnection>& Igc2,
                      const std::shared_ptr<ImageMatcher>& Match) {
            return std::make_shared<IgcImageToImageMatch>(Igc1, Igc2, Match);
          }),
          "Igc1"_a, "Igc2"_a, "Match"_a);
    c.def(
        "match",
        [](const IgcImageToImageMatch& self, const ImageCoordinate& Ic1) {
          ImageCoordinate out0{};
          double out1{};
          double out2{};
          bool out3{};
          int* out4{};
          self.match(Ic1, out0, out1, out2, out3, out4);
          return nb::make_tuple(out0, out1, out2, out3, out4);
        },
        "Ic1"_a, doc("match"));
    c.def_prop_ro(
        "image_ground_connection1",
        nb::overload_cast<>(&IgcImageToImageMatch::image_ground_connection1,
                            nb::const_),
        doc("image_ground_connection1"));
    c.def_prop_ro(
        "image_ground_connection2",
        nb::overload_cast<>(&IgcImageToImageMatch::image_ground_connection2,
                            nb::const_),
        doc("image_ground_connection2"));
    c.def_prop_ro(
        "matcher",
        nb::overload_cast<>(&IgcImageToImageMatch::matcher, nb::const_),
        doc("matcher"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_init(
        c, 1,
        {"image_ground_connection1", "image_ground_connection2", "matcher"});
    cxx_python_rules_nb::register_type<IgcImageToImageMatch>();
  }
}
