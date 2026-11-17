// Python bindings for forstner_feature_detector.h, image_ground_connection.h (converted from forstner_feature_detector.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "forstner_feature_detector.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_forstner_feature_detector(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::ForstnerFeatureDetector");
    nb::class_<ForstnerFeatureDetector, FeatureDetector> c(
        m, "ForstnerFeatureDetector", doc());
    c.def(nb::new_([](int Basic_ip_large_number, int Maximum_weight_threshold,
                      int Forstner_max_window_large_size,
                      int Forstner_max_window_small_size,
                      int Forstner_window_size, double Roundness_threshold,
                      double Weight_threshold, double Basic_robert_threshold) {
            return std::make_shared<ForstnerFeatureDetector>(
                Basic_ip_large_number, Maximum_weight_threshold,
                Forstner_max_window_large_size, Forstner_max_window_small_size,
                Forstner_window_size, Roundness_threshold, Weight_threshold,
                Basic_robert_threshold);
          }),
          "Basic_ip_large_number"_a = 1000,
          "Maximum_weight_threshold"_a = 10000,
          "Forstner_max_window_large_size"_a = 9,
          "Forstner_max_window_small_size"_a = 7, "Forstner_window_size"_a = 3,
          "Roundness_threshold"_a = 0.2, "Weight_threshold"_a = 1.0,
          "Basic_robert_threshold"_a = 1.2);
    c.def("interest_point_detect",
          &ForstnerFeatureDetector::interest_point_detect, "Img"_a,
          doc("interest_point_detect"));
    c.def_prop_ro(
        "basic_ip_large_number",
        nb::overload_cast<>(&ForstnerFeatureDetector::basic_ip_large_number,
                            nb::const_),
        doc("basic_ip_large_number"));
    c.def_prop_ro(
        "maximum_weight_threshold",
        nb::overload_cast<>(&ForstnerFeatureDetector::maximum_weight_threshold,
                            nb::const_),
        doc("maximum_weight_threshold"));
    c.def_prop_ro("forstner_max_window_large_size",
                  nb::overload_cast<>(
                      &ForstnerFeatureDetector::forstner_max_window_large_size,
                      nb::const_),
                  doc("forstner_max_window_large_size"));
    c.def_prop_ro("forstner_max_window_small_size",
                  nb::overload_cast<>(
                      &ForstnerFeatureDetector::forstner_max_window_small_size,
                      nb::const_),
                  doc("forstner_max_window_small_size"));
    c.def_prop_ro(
        "forstner_window_size",
        nb::overload_cast<>(&ForstnerFeatureDetector::forstner_window_size,
                            nb::const_),
        doc("forstner_window_size"));
    c.def_prop_ro(
        "roundness_threshold",
        nb::overload_cast<>(&ForstnerFeatureDetector::roundness_threshold,
                            nb::const_),
        doc("roundness_threshold"));
    c.def_prop_ro("weight_threshold",
                  nb::overload_cast<>(
                      &ForstnerFeatureDetector::weight_threshold, nb::const_),
                  doc("weight_threshold"));
    c.def_prop_ro(
        "basic_robert_threshold",
        nb::overload_cast<>(&ForstnerFeatureDetector::basic_robert_threshold,
                            nb::const_),
        doc("basic_robert_threshold"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ForstnerFeatureDetector>();
  }
}
