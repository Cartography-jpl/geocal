// Python bindings for geometric_model.h (converted from geometric_model.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geometric_model.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_geometric_model(nb::module_& m)
{
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): GenericObject; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs(
        "GeoCal::Observable<GeoCal::GeometricTiePoints>");
    nb::class_<Observable<GeometricTiePoints>> c(
        m, "ObservableGeometricTiePoints", doc(), nb::dynamic_attr(),
        nb::is_weak_referenceable());
    c.def("add_observer_and_keep_reference",
          &Observable<GeometricTiePoints>::add_observer_and_keep_reference,
          "Obs"_a, doc("add_observer_and_keep_reference"));
    c.def("add_observer",
          nb::overload_cast<Observer<GeometricTiePoints>&>(
              &Observable<GeometricTiePoints>::add_observer),
          "Obs"_a, doc("add_observer"));
    c.def("remove_observer", &Observable<GeometricTiePoints>::remove_observer,
          "Obs"_a, doc("remove_observer"));
    cxx_python_rules_nb::register_type<Observable<GeometricTiePoints>>();
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): GenericObject; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs(
        "GeoCal::Observer<GeoCal::GeometricTiePoints>");
    nb::class_<Observer<GeometricTiePoints>> c(m, "ObserverGeometricTiePoints",
                                               doc(), nb::dynamic_attr(),
                                               nb::is_weak_referenceable());
    c.def(nb::new_(
        []() { return std::make_shared<Observer<GeometricTiePoints>>(); }));
    c.def("notify_update", &Observer<GeometricTiePoints>::notify_update,
          "Observed_object"_a, doc("notify_update"));
    c.def("notify_add",
          nb::overload_cast<GeometricTiePoints&>(
              &Observer<GeometricTiePoints>::notify_add),
          "Observed_object"_a, doc("notify_add"));
    c.def("notify_remove",
          nb::overload_cast<GeometricTiePoints&>(
              &Observer<GeometricTiePoints>::notify_remove),
          "Observed_object"_a, doc("notify_remove"));
    cxx_python_rules_nb::register_type<Observer<GeometricTiePoints>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GeometricModel");
    // Not nanobind bases: Observer<GeometricTiePoints> (not at offset 0 in the C++ object, which
    // nanobind needs; their methods are bound here).
    nb::class_<GeometricModel> c(m, "GeometricModel", doc(), nb::dynamic_attr(),
                                 nb::is_weak_referenceable());
    c.def("notify_update", &Observer<GeometricTiePoints>::notify_update,
          "Observed_object"_a, doc("notify_update"));
    c.def("notify_add",
          nb::overload_cast<GeometricTiePoints&>(
              &Observer<GeometricTiePoints>::notify_add),
          "Observed_object"_a, doc("notify_add"));
    c.def("notify_remove",
          nb::overload_cast<GeometricTiePoints&>(
              &Observer<GeometricTiePoints>::notify_remove),
          "Observed_object"_a, doc("notify_remove"));
    c.def("original_image_coordinate",
          &GeometricModel::original_image_coordinate, "Resampled_ic"_a,
          doc("original_image_coordinate"));
    c.def("resampled_image_coordinate",
          &GeometricModel::resampled_image_coordinate, "Resampled_ic"_a,
          doc("resampled_image_coordinate"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<GeometricModel>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GeometricTiePoints");
    // Not nanobind bases: Observable<GeometricTiePoints> (not at offset 0 in the C++ object, which
    // nanobind needs; their methods are bound here).
    nb::class_<GeometricTiePoints> c(m, "GeometricTiePoints", doc(),
                                     nb::dynamic_attr(),
                                     nb::is_weak_referenceable());
    // Observable<GeometricTiePoints> isn't at offset 0 (Printable is first),
    // which a nanobind base needs.
    cxx_python_rules_nb::cxx_bases(c, {"ObservableGeometricTiePoints"});
    c.def("add_observer_and_keep_reference",
          &Observable<GeometricTiePoints>::add_observer_and_keep_reference,
          "Obs"_a, doc("add_observer_and_keep_reference"));
    c.def(nb::new_([]() { return std::make_shared<GeometricTiePoints>(); }));
    c.def("add_point", &GeometricTiePoints::add_point, "Resampled_ic"_a,
          "Original_ic"_a, doc("add_point"));
    c.def("start_replacing", &GeometricTiePoints::start_replacing,
          doc("start_replacing"));
    c.def("remove_point", &GeometricTiePoints::remove_point, "Index"_a,
          doc("remove_point"));
    c.def("notify_update", &GeometricTiePoints::notify_update,
          doc("notify_update"));
    c.def("add_observer", &GeometricTiePoints::add_observer, "Obs"_a,
          doc("add_observer"));
    c.def("remove_observer", &GeometricTiePoints::remove_observer, "Obs"_a,
          doc("remove_observer"));
    c.def_prop_ro("x", nb::overload_cast<>(&GeometricTiePoints::x, nb::const_),
                  doc("x"));
    c.def_prop_ro("y", nb::overload_cast<>(&GeometricTiePoints::y, nb::const_),
                  doc("y"));
    c.def_prop_ro(
        "number_point",
        nb::overload_cast<>(&GeometricTiePoints::number_point, nb::const_),
        doc("number_point"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<GeometricTiePoints>();
  }
}
