// Python bindings for quadratic_geometric_model.h (converted from quadratic_geometric_model.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "quadratic_geometric_model.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_quadratic_geometric_model(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::QuadraticGeometricModel");
    nb::class_<QuadraticGeometricModel, GeometricModel> c(
        m, "QuadraticGeometricModel", doc());
    nb::enum_<QuadraticGeometricModel::FitType>(c, "FitType",
                                                nb::is_arithmetic())
        .value("LINEAR", QuadraticGeometricModel::LINEAR)
        .value("QUADRATIC", QuadraticGeometricModel::QUADRATIC)
        .export_values();
    c.def(nb::new_([](QuadraticGeometricModel::FitType ft, double Magnify_line,
                      double Magnify_sample) {
            return std::make_shared<QuadraticGeometricModel>(ft, Magnify_line,
                                                             Magnify_sample);
          }),
          "ft"_a = QuadraticGeometricModel::LINEAR, "Magnify_line"_a = 1.0,
          "Magnify_sample"_a = 1.0);
    c.def(nb::new_([](const std::shared_ptr<GeometricTiePoints>& Tp,
                      int Min_tp_to_fit, QuadraticGeometricModel::FitType ft,
                      double Magnify_line, double Magnify_sample) {
            return std::make_shared<QuadraticGeometricModel>(
                Tp, Min_tp_to_fit, ft, Magnify_line, Magnify_sample);
          }),
          "Tp"_a, "Min_tp_to_fit"_a, "ft"_a = QuadraticGeometricModel::LINEAR,
          "Magnify_line"_a = 1.0, "Magnify_sample"_a = 1.0);
    c.def("fit_transformation",
          nb::overload_cast<const GeometricTiePoints&>(
              &QuadraticGeometricModel::fit_transformation),
          "Tp"_a, doc("fit_transformation"));
    c.def_prop_ro(
        "tie_points",
        nb::overload_cast<>(&QuadraticGeometricModel::tie_points, nb::const_),
        doc("tie_points"));
    c.def_prop_ro("transformation",
                  nb::overload_cast<>(&QuadraticGeometricModel::transformation,
                                      nb::const_),
                  doc("transformation"));
    c.def_prop_ro(
        "inverse_transformation",
        nb::overload_cast<>(&QuadraticGeometricModel::inverse_transformation,
                            nb::const_),
        doc("inverse_transformation"));
    c.def_prop_rw(
        "magnify_line",
        nb::overload_cast<>(&QuadraticGeometricModel::magnify_line, nb::const_),
        [](QuadraticGeometricModel& self, const double& v) {
          self.magnify_line(v);
        },
        doc("magnify_line"));
    c.def_prop_rw(
        "magnify_sample",
        nb::overload_cast<>(&QuadraticGeometricModel::magnify_sample,
                            nb::const_),
        [](QuadraticGeometricModel& self, const double& v) {
          self.magnify_sample(v);
        },
        doc("magnify_sample"));
    c.def_prop_ro(
        "fit_type",
        nb::overload_cast<>(&QuadraticGeometricModel::fit_type, nb::const_),
        doc("fit_type"));
    c.def_prop_ro(
        "min_number_tie_point_to_fit",
        nb::overload_cast<>(
            &QuadraticGeometricModel::min_number_tie_point_to_fit, nb::const_),
        doc("min_number_tie_point_to_fit"));
    c.def_prop_ro(
        "enough_tie_point_to_fit",
        nb::overload_cast<>(&QuadraticGeometricModel::enough_tie_point_to_fit,
                            nb::const_),
        doc("enough_tie_point_to_fit"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<QuadraticGeometricModel>();
  }
}
