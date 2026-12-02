// Python bindings for feature_detector.h, image_ground_connection.h (converted from feature_detector.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "feature_detector.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_feature_detector(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::InterestPoint");
    nb::class_<InterestPoint> c(m, "InterestPoint", doc(), nb::dynamic_attr(),
                                nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<InterestPoint>(); }));
    c.def(nb::new_([](const ImageCoordinate& Ic, double Weight) {
            return std::make_shared<InterestPoint>(Ic, Weight);
          }),
          "Ic"_a, "Weight"_a);
    c.def_rw("image_coordinate", &InterestPoint::image_coordinate);
    c.def_rw("weight", &InterestPoint::weight);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The %extend of feature_detector.i (python 2's comparison protocol;
    // kept as a method), and the rich comparisons from it.
    c.def(
        "compare",
        [](const InterestPoint& self, const InterestPoint& I2) {
          if(self < I2)
            return -1;
          if(I2 < self)
            return 1;
          return 0;
        },
        "I2"_a);
    c.def(
        "__lt__",
        [](const InterestPoint& A, const InterestPoint& B) { return A < B; },
        nb::is_operator());
    cxx_python_rules_nb::register_type<InterestPoint>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::FeatureDetector");
    nb::class_<FeatureDetector> c(m, "FeatureDetector", doc(),
                                  nb::dynamic_attr(),
                                  nb::is_weak_referenceable());
    c.def("interest_point_detect", &FeatureDetector::interest_point_detect,
          "Img"_a, doc("interest_point_detect"));
    c.def("_interest_point_grid_raw",
          nb::overload_cast<const RasterImage&, const GroundMask&, int, int,
                            int, int, int>(
              &FeatureDetector::interest_point_grid_ptr, nb::const_),
          "Img"_a, "M"_a, "i"_a, "j"_a, "Number_grid_line"_a,
          "Number_grid_sample"_a, "Border"_a = 0,
          doc("interest_point_grid_ptr"));
    c.def("_interest_point_grid_raw",
          nb::overload_cast<const RasterImage&, int, int, int, int, int>(
              &FeatureDetector::interest_point_grid_ptr, nb::const_),
          "Img"_a, "i"_a, "j"_a, "Number_grid_line"_a, "Number_grid_sample"_a,
          "Border"_a = 0, doc("interest_point_grid_ptr"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<FeatureDetector>();
  }
  {
    auto c = cxx_python_rules_nb::unhashable(
        nb::bind_vector<std::vector<InterestPoint>>(
            m, "Vector_InterestPoint", nb::dynamic_attr(),
            nb::is_weak_referenceable()));
    cxx_python_rules_nb::pickle_vector(c);
  }
}
