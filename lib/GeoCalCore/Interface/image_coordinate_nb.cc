// Python bindings for image_coordinate.h (converted from image_coordinate.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "image_coordinate.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// Not converted, not needed: an OUTPUT typemap (the converter returns OUTPUT arguments) (5x)
void init_image_coordinate(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ImageCoordinate");
    nb::class_<ImageCoordinate> c(m, "ImageCoordinate", doc(),
                                  nb::dynamic_attr(),
                                  nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<ImageCoordinate>(); }));
    c.def(nb::new_([](double Line, double Sample) {
            return std::make_shared<ImageCoordinate>(Line, Sample);
          }),
          "Line"_a, "Sample"_a);
    c.def(nb::new_([](const VicarImageCoordinate& Vic) {
            return std::make_shared<ImageCoordinate>(Vic);
          }),
          "Vic"_a);
    c.def_rw("line", &ImageCoordinate::line);
    c.def_rw("sample", &ImageCoordinate::sample);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ImageCoordinate>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::VicarImageCoordinate");
    nb::class_<VicarImageCoordinate> c(m, "VicarImageCoordinate", doc(),
                                       nb::dynamic_attr(),
                                       nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<VicarImageCoordinate>(); }));
    c.def(nb::new_([](double Line, double Sample) {
            return std::make_shared<VicarImageCoordinate>(Line, Sample);
          }),
          "Line"_a, "Sample"_a);
    c.def(nb::new_([](const ImageCoordinate& Vic) {
            return std::make_shared<VicarImageCoordinate>(Vic);
          }),
          "Vic"_a);
    c.def_rw("line", &VicarImageCoordinate::line);
    c.def_rw("sample", &VicarImageCoordinate::sample);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<VicarImageCoordinate>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::ImageCoordinateWithDerivative");
    nb::class_<ImageCoordinateWithDerivative> c(
        m, "ImageCoordinateWithDerivative", doc(), nb::dynamic_attr(),
        nb::is_weak_referenceable());
    c.def(nb::new_(
        []() { return std::make_shared<ImageCoordinateWithDerivative>(); }));
    c.def(nb::new_([](const AutoDerivative<double>& Line,
                      const AutoDerivative<double>& Sample) {
            return std::make_shared<ImageCoordinateWithDerivative>(Line,
                                                                   Sample);
          }),
          "Line"_a, "Sample"_a);
    c.def("value", &ImageCoordinateWithDerivative::value, doc("value"));
    c.def_rw("line", &ImageCoordinateWithDerivative::line);
    c.def_rw("sample", &ImageCoordinateWithDerivative::sample);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ImageCoordinateWithDerivative>();
  }
  {
    auto c = cxx_python_rules_nb::unhashable(
        nb::bind_vector<std::vector<ImageCoordinate>>(
            m, "Vector_ImageCoordinate", nb::dynamic_attr(),
            nb::is_weak_referenceable()));
    cxx_python_rules_nb::pickle_vector(c);
  }
  {
    auto c = cxx_python_rules_nb::unhashable(
        nb::bind_vector<std::vector<std::shared_ptr<ImageCoordinate>>>(
            m, "Vector_ImageCoordinatePtr", nb::dynamic_attr(),
            nb::is_weak_referenceable()));
    cxx_python_rules_nb::pickle_vector(c);
  }
}
