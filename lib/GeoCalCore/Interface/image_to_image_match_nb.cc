// Python bindings for image_to_image_match.h (converted from image_to_image_match.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "image_to_image_match.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_image_to_image_match(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ImageToImageMatch");
    nb::class_<ImageToImageMatch> c(m, "ImageToImageMatch", doc(),
                                    nb::dynamic_attr(),
                                    nb::is_weak_referenceable());
    c.def(
        "match",
        [](const ImageToImageMatch& self, const ImageCoordinate& Ic1) {
          ImageCoordinate out0{};
          double out1{};
          double out2{};
          bool out3{};
          int out4{};
          self.match(Ic1, out0, out1, out2, out3, &out4);
          return nb::make_tuple(out0, out1, out2, out3, out4);
        },
        "Ic1"_a, doc("match"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ImageToImageMatch>();
  }
}
