// Python bindings for frame_coordinate.h (converted from frame_coordinate.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "frame_coordinate.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// Not converted, not needed: an OUTPUT typemap (the converter returns OUTPUT arguments) (4x)
void init_frame_coordinate(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::FrameCoordinate");
    nb::class_<FrameCoordinate> c(m, "FrameCoordinate", doc(),
                                  nb::dynamic_attr(),
                                  nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<FrameCoordinate>(); }));
    c.def(nb::new_([](double L, double S) {
            return std::make_shared<FrameCoordinate>(L, S);
          }),
          "L"_a, "S"_a);
    c.def_rw("line", &FrameCoordinate::line);
    c.def_rw("sample", &FrameCoordinate::sample);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<FrameCoordinate>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::FrameCoordinateWithDerivative");
    nb::class_<FrameCoordinateWithDerivative> c(
        m, "FrameCoordinateWithDerivative", doc(), nb::dynamic_attr(),
        nb::is_weak_referenceable());
    c.def(nb::new_(
        []() { return std::make_shared<FrameCoordinateWithDerivative>(); }));
    c.def(nb::new_([](const AutoDerivative<double>& L,
                      const AutoDerivative<double>& S) {
            return std::make_shared<FrameCoordinateWithDerivative>(L, S);
          }),
          "L"_a, "S"_a);
    c.def(nb::new_([](const FrameCoordinate& F) {
            return std::make_shared<FrameCoordinateWithDerivative>(F);
          }),
          "F"_a);
    c.def_prop_ro(
        "value",
        nb::overload_cast<>(&FrameCoordinateWithDerivative::value, nb::const_),
        doc("value"));
    c.def_rw("line", &FrameCoordinateWithDerivative::line);
    c.def_rw("sample", &FrameCoordinateWithDerivative::sample);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<FrameCoordinateWithDerivative>();
  }
}
