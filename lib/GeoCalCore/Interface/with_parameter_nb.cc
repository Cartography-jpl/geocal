// Python bindings for with_parameter.h (converted from with_parameter.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "with_parameter.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

namespace {
class PyWithParameter : public WithParameter {
public:
  NB_TRAMPOLINE(WithParameter);
  PyWithParameter() : WithParameter() {}
  blitz::Array<double, 1> parameter() const override
  {
    NB_OVERRIDE_NAME("_v_parameter", parameter);
  }
  void parameter(const blitz::Array<double, 1>& V) override
  {
    NB_OVERRIDE_NAME("_v_parameter", parameter, V);
  }
  ArrayAd<double, 1> parameter_with_derivative() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_with_derivative", parameter_with_derivative);
  }
  void parameter_with_derivative(const ArrayAd<double, 1>& V) override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("_v_parameter_with_derivative",
                                     parameter_with_derivative, V);
  }
  std::vector<std::string> parameter_name() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_name", parameter_name);
  }
  blitz::Array<double, 1> parameter_subset() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_subset", parameter_subset);
  }
  void parameter_subset(const blitz::Array<double, 1>& V) override
  {
    NB_OVERRIDE_NAME("_v_parameter_subset", parameter_subset, V);
  }
  ArrayAd<double, 1> parameter_with_derivative_subset() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_with_derivative_subset",
                     parameter_with_derivative_subset);
  }
  void parameter_with_derivative_subset(const ArrayAd<double, 1>& V) override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("_v_parameter_with_derivative_subset",
                                     parameter_with_derivative_subset, V);
  }
  std::vector<std::string> parameter_name_subset() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_name_subset", parameter_name_subset);
  }
  blitz::Array<bool, 1> parameter_mask() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_mask", parameter_mask);
  }
};
}

CXX_PYTHON_RULES_NB_DIRECTOR_SERIALIZATION(PyWithParameter, WithParameter,
                                           WithParameter)

void init_with_parameter(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::WithParameter");
    nb::class_<WithParameter, PyWithParameter> c(m, "WithParameter", doc(),
                                                 nb::dynamic_attr(),
                                                 nb::is_weak_referenceable());
    // The names the trampoline overrides (a python subclass may define
    // them); without a binding nanobind's lookup fails.
    c.def("_v_parameter_name",
          [](const WithParameter& self) { return self.parameter_name(); });
    c.def("_v_parameter_name_subset", [](const WithParameter& self) {
      return self.parameter_name_subset();
    });
    c.def("_v_parameter_mask", [](const WithParameter& self) {
      if(dynamic_cast<const PyWithParameter*>(&self))
        return self.WithParameter::parameter_mask();
      return self.parameter_mask();
    });

    // SWIG's implicit default constructor (the .i declares none).
    c.def(nb::init<>());
    c.def("add_identity_gradient", &WithParameter::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def("_v_parameter", [](const WithParameter& self) -> decltype(auto) {
      if(dynamic_cast<const PyWithParameter*>(&self))
        return self.WithParameter::parameter();
      return self.parameter();
    });
    c.def(
        "_v_parameter",
        [](WithParameter& self, const blitz::Array<double, 1>& v) {
          if(dynamic_cast<PyWithParameter*>(&self))
            self.WithParameter::parameter(v);
          else
            self.parameter(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          [](const WithParameter& self) -> decltype(auto) {
            if(dynamic_cast<const PyWithParameter*>(&self))
              return self.WithParameter::parameter_with_derivative();
            return self.parameter_with_derivative();
          });
    c.def(
        "_v_parameter_with_derivative",
        [](WithParameter& self, const ArrayAd<double, 1>& v) {
          if(dynamic_cast<PyWithParameter*>(&self))
            self.WithParameter::parameter_with_derivative(v);
          else
            self.parameter_with_derivative(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_with_derivative",
        [](nb::handle self) {
          return self.attr("_v_parameter_with_derivative")();
        },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_with_derivative")(v);
        },
        doc("parameter_with_derivative"));
    c.def_prop_ro(
        "parameter_name",
        nb::overload_cast<>(&WithParameter::parameter_name, nb::const_),
        doc("parameter_name"));
    c.def("_v_parameter_subset",
          [](const WithParameter& self) -> decltype(auto) {
            if(dynamic_cast<const PyWithParameter*>(&self))
              return self.WithParameter::parameter_subset();
            return self.parameter_subset();
          });
    c.def(
        "_v_parameter_subset",
        [](WithParameter& self, const blitz::Array<double, 1>& v) {
          if(dynamic_cast<PyWithParameter*>(&self))
            self.WithParameter::parameter_subset(v);
          else
            self.parameter_subset(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_subset",
        [](nb::handle self) { return self.attr("_v_parameter_subset")(); },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_subset")(v);
        },
        doc("parameter_subset"));
    c.def("_v_parameter_with_derivative_subset",
          [](const WithParameter& self) -> decltype(auto) {
            if(dynamic_cast<const PyWithParameter*>(&self))
              return self.WithParameter::parameter_with_derivative_subset();
            return self.parameter_with_derivative_subset();
          });
    c.def(
        "_v_parameter_with_derivative_subset",
        [](WithParameter& self, const ArrayAd<double, 1>& v) {
          if(dynamic_cast<PyWithParameter*>(&self))
            self.WithParameter::parameter_with_derivative_subset(v);
          else
            self.parameter_with_derivative_subset(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_with_derivative_subset",
        [](nb::handle self) {
          return self.attr("_v_parameter_with_derivative_subset")();
        },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_with_derivative_subset")(v);
        },
        doc("parameter_with_derivative_subset"));
    c.def_prop_ro(
        "parameter_name_subset",
        nb::overload_cast<>(&WithParameter::parameter_name_subset, nb::const_),
        doc("parameter_name_subset"));
    c.def_prop_ro(
        "parameter_mask",
        nb::overload_cast<>(&WithParameter::parameter_mask, nb::const_),
        doc("parameter_mask"));
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<WithParameter>();
    cxx_python_rules_nb::register_alias<PyWithParameter, WithParameter>();
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): WithParameter; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs("GeoCal::WithParameterNested");
    nb::class_<WithParameterNested> c(m, "WithParameterNested", doc(),
                                      nb::dynamic_attr(),
                                      nb::is_weak_referenceable());
    cxx_python_rules_nb::cxx_bases(c, {"WithParameter"});
    c.def(nb::new_([]() { return std::make_shared<WithParameterNested>(); }));
    c.def("add_object", &WithParameterNested::add_object, "Obj"_a,
          doc("add_object"));
    c.def("clear_object", &WithParameterNested::clear_object,
          doc("clear_object"));
    c.def("add_identity_gradient", &WithParameterNested::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def("_v_parameter",
          nb::overload_cast<>(&WithParameterNested::parameter, nb::const_));
    c.def(
        "_v_parameter",
        [](WithParameterNested& self, const blitz::Array<double, 1>& v) {
          self.parameter(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          nb::overload_cast<>(&WithParameterNested::parameter_with_derivative,
                              nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](WithParameterNested& self, const ArrayAd<double, 1>& v) {
          self.parameter_with_derivative(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_with_derivative",
        [](nb::handle self) {
          return self.attr("_v_parameter_with_derivative")();
        },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_with_derivative")(v);
        },
        doc("parameter_with_derivative"));
    c.def_prop_ro(
        "parameter_name",
        nb::overload_cast<>(&WithParameterNested::parameter_name, nb::const_),
        doc("parameter_name"));
    c.def("_v_parameter_subset",
          nb::overload_cast<>(&WithParameterNested::parameter_subset,
                              nb::const_));
    c.def(
        "_v_parameter_subset",
        [](WithParameterNested& self, const blitz::Array<double, 1>& v) {
          self.parameter_subset(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_subset",
        [](nb::handle self) { return self.attr("_v_parameter_subset")(); },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_subset")(v);
        },
        doc("parameter_subset"));
    c.def("_v_parameter_with_derivative_subset",
          nb::overload_cast<>(
              &WithParameterNested::parameter_with_derivative_subset,
              nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](WithParameterNested& self, const ArrayAd<double, 1>& v) {
          self.parameter_with_derivative_subset(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_with_derivative_subset",
        [](nb::handle self) {
          return self.attr("_v_parameter_with_derivative_subset")();
        },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_with_derivative_subset")(v);
        },
        doc("parameter_with_derivative_subset"));
    c.def_prop_ro("parameter_name_subset",
                  nb::overload_cast<>(
                      &WithParameterNested::parameter_name_subset, nb::const_),
                  doc("parameter_name_subset"));
    c.def_prop_ro(
        "parameter_mask",
        nb::overload_cast<>(&WithParameterNested::parameter_mask, nb::const_),
        doc("parameter_mask"));
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<WithParameterNested>();
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): WithParameter; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs("GeoCal::WithParameterShare");
    nb::class_<WithParameterShare> c(m, "WithParameterShare", doc(),
                                     nb::dynamic_attr(),
                                     nb::is_weak_referenceable());
    cxx_python_rules_nb::cxx_bases(c, {"WithParameter"});
    c.def(nb::new_([]() { return std::make_shared<WithParameterShare>(); }));
    c.def("add_object", &WithParameterShare::add_object, "Obj"_a,
          doc("add_object"));
    c.def("clear_object", &WithParameterShare::clear_object,
          doc("clear_object"));
    c.def("add_identity_gradient", &WithParameterShare::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def("_v_parameter_mask",
          nb::overload_cast<>(&WithParameterShare::parameter_mask, nb::const_));
    c.def(
        "_v_parameter_mask",
        [](WithParameterShare& self, const blitz::Array<bool, 1>& v) {
          self.parameter_mask(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_mask",
        [](nb::handle self) { return self.attr("_v_parameter_mask")(); },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_mask")(v);
        },
        doc("parameter_mask"));
    c.def("_v_parameter",
          nb::overload_cast<>(&WithParameterShare::parameter, nb::const_));
    c.def(
        "_v_parameter",
        [](WithParameterShare& self, const blitz::Array<double, 1>& v) {
          self.parameter(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          nb::overload_cast<>(&WithParameterShare::parameter_with_derivative,
                              nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](WithParameterShare& self, const ArrayAd<double, 1>& v) {
          self.parameter_with_derivative(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_with_derivative",
        [](nb::handle self) {
          return self.attr("_v_parameter_with_derivative")();
        },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_with_derivative")(v);
        },
        doc("parameter_with_derivative"));
    c.def_prop_ro(
        "parameter_name",
        nb::overload_cast<>(&WithParameterShare::parameter_name, nb::const_),
        doc("parameter_name"));
    c.def(
        "_v_parameter_subset",
        nb::overload_cast<>(&WithParameterShare::parameter_subset, nb::const_));
    c.def(
        "_v_parameter_subset",
        [](WithParameterShare& self, const blitz::Array<double, 1>& v) {
          self.parameter_subset(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_subset",
        [](nb::handle self) { return self.attr("_v_parameter_subset")(); },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_subset")(v);
        },
        doc("parameter_subset"));
    c.def(
        "_v_parameter_with_derivative_subset",
        nb::overload_cast<>(
            &WithParameterShare::parameter_with_derivative_subset, nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](WithParameterShare& self, const ArrayAd<double, 1>& v) {
          self.parameter_with_derivative_subset(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_with_derivative_subset",
        [](nb::handle self) {
          return self.attr("_v_parameter_with_derivative_subset")();
        },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_with_derivative_subset")(v);
        },
        doc("parameter_with_derivative_subset"));
    c.def_prop_ro("parameter_name_subset",
                  nb::overload_cast<>(
                      &WithParameterShare::parameter_name_subset, nb::const_),
                  doc("parameter_name_subset"));
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<WithParameterShare>();
  }
}
