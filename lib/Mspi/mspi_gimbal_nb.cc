// Python bindings for mspi_gimbal.h (converted from mspi_gimbal.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "mspi_gimbal.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_mspi_gimbal(nb::module_& m)
{
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): GenericObject; their methods are bound here.
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::Observable<GeoCal::MspiGimbal>");
    nb::class_<Observable<MspiGimbal>> c(m, "ObservableMspiGimbal", doc(),
                                         nb::dynamic_attr(),
                                         nb::is_weak_referenceable());
    c.def("add_observer_and_keep_reference",
          &Observable<MspiGimbal>::add_observer_and_keep_reference, "Obs"_a,
          doc("add_observer_and_keep_reference"));
    c.def("add_observer",
          nb::overload_cast<Observer<MspiGimbal>&>(
              &Observable<MspiGimbal>::add_observer),
          "Obs"_a, doc("add_observer"));
    c.def("remove_observer", &Observable<MspiGimbal>::remove_observer, "Obs"_a,
          doc("remove_observer"));
    cxx_python_rules_nb::register_type<Observable<MspiGimbal>>();
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): GenericObject; their methods are bound here.
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::Observer<GeoCal::MspiGimbal>");
    nb::class_<Observer<MspiGimbal>> c(m, "ObserverMspiGimbal", doc(),
                                       nb::dynamic_attr(),
                                       nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<Observer<MspiGimbal>>(); }));
    c.def("notify_update", &Observer<MspiGimbal>::notify_update,
          "Observed_object"_a, doc("notify_update"));
    c.def("notify_add",
          nb::overload_cast<MspiGimbal&>(&Observer<MspiGimbal>::notify_add),
          "Observed_object"_a, doc("notify_add"));
    c.def("notify_remove",
          nb::overload_cast<MspiGimbal&>(&Observer<MspiGimbal>::notify_remove),
          "Observed_object"_a, doc("notify_remove"));
    cxx_python_rules_nb::register_type<Observer<MspiGimbal>>();
  }
  {
    // Not nanobind bases: Observable<MspiGimbal>, WithParameter (not at
    // offset 0 in the C++ object, which nanobind needs); their methods are
    // bound here.
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MspiGimbal");
    nb::class_<MspiGimbal> c(m, "MspiGimbal", doc(), nb::dynamic_attr(),
                             nb::is_weak_referenceable());
    cxx_python_rules_nb::cxx_bases(c,
                                   {"WithParameter", "ObservableMspiGimbal"});
    c.def("add_identity_gradient", &MspiGimbal::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_rw(
        "parameter", [](const MspiGimbal& self) { return self.parameter(); },
        [](MspiGimbal& self, const blitz::Array<double, 1>& v) {
          self.parameter(v);
        },
        doc("parameter"));
    c.def_prop_rw(
        "parameter_with_derivative",
        [](const MspiGimbal& self) { return self.parameter_with_derivative(); },
        [](MspiGimbal& self, const ArrayAd<double, 1>& v) {
          self.parameter_with_derivative(v);
        },
        doc("parameter_with_derivative"));
    c.def_prop_ro(
        "parameter_name",
        [](const MspiGimbal& self) { return self.parameter_name(); },
        doc("parameter_name"));
    c.def_prop_rw(
        "parameter_subset",
        [](const MspiGimbal& self) { return self.parameter_subset(); },
        [](MspiGimbal& self, const blitz::Array<double, 1>& v) {
          self.parameter_subset(v);
        },
        doc("parameter_subset"));
    c.def_prop_rw(
        "parameter_with_derivative_subset",
        [](const MspiGimbal& self) {
          return self.parameter_with_derivative_subset();
        },
        [](MspiGimbal& self, const ArrayAd<double, 1>& v) {
          self.parameter_with_derivative_subset(v);
        },
        doc("parameter_with_derivative_subset"));
    c.def_prop_ro(
        "parameter_name_subset",
        [](const MspiGimbal& self) { return self.parameter_name_subset(); },
        doc("parameter_name_subset"));
    c.def(nb::new_([](double Epsilon, double Psi, double Theta) {
            return std::make_shared<MspiGimbal>(Epsilon, Psi, Theta);
          }),
          "Epsilon"_a, "Psi"_a, "Theta"_a);
    c.def(nb::new_([](const std::string& File_name,
                      const std::string& Extra_config_file) {
            return std::make_shared<MspiGimbal>(File_name, Extra_config_file);
          }),
          "File_name"_a, "Extra_config_file"_a = "");
    c.def("add_observer", &MspiGimbal::add_observer, "Obs"_a,
          doc("add_observer"));
    c.def("remove_observer", &MspiGimbal::remove_observer, "Obs"_a,
          doc("remove_observer"));
    c.def("read_config_file",
          nb::overload_cast<const std::string&, const std::string&>(
              &MspiGimbal::read_config_file),
          "File_name"_a, "Extra_config_file"_a = "", doc("read_config_file"));
    c.def("station_to_sc_with_derivative",
          &MspiGimbal::station_to_sc_with_derivative, "Gimbal_pos"_a,
          doc("station_to_sc_with_derivative"));
    c.def("station_to_sc", &MspiGimbal::station_to_sc, "Gimbal_pos"_a,
          doc("station_to_sc"));
    c.def("add_observer_and_keep_reference",
          &MspiGimbal::add_observer_and_keep_reference, "Obs"_a,
          doc("add_observer_and_keep_reference"));
    c.def_prop_ro("epsilon",
                  nb::overload_cast<>(&MspiGimbal::epsilon, nb::const_),
                  doc("epsilon"));
    c.def_prop_ro(
        "epsilon_with_derivative",
        nb::overload_cast<>(&MspiGimbal::epsilon_with_derivative, nb::const_),
        doc("epsilon_with_derivative"));
    c.def_prop_ro("psi", nb::overload_cast<>(&MspiGimbal::psi, nb::const_),
                  doc("psi"));
    c.def_prop_ro(
        "psi_with_derivative",
        nb::overload_cast<>(&MspiGimbal::psi_with_derivative, nb::const_),
        doc("psi_with_derivative"));
    c.def_prop_ro("theta", nb::overload_cast<>(&MspiGimbal::theta, nb::const_),
                  doc("theta"));
    c.def_prop_ro(
        "theta_with_derivative",
        nb::overload_cast<>(&MspiGimbal::theta_with_derivative, nb::const_),
        doc("theta_with_derivative"));
    c.def_prop_rw(
        "parameter_mask",
        nb::overload_cast<>(&MspiGimbal::parameter_mask, nb::const_),
        [](MspiGimbal& self, const blitz::Array<bool, 1>& v) {
          self.parameter_mask(v);
        },
        doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<MspiGimbal>();
  }
}
