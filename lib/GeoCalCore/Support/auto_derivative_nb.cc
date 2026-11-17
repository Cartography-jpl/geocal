// The math functions (sqrt, ...) for AutoDerivative are in namespace
// std (auto_derivative.h), next to the standard's template overloads, so
// they are picked with a cast.
// Python bindings for auto_derivative.h (converted from auto_derivative.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "auto_derivative.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// HAND CONVERT: %template(ArrayAutoDerivativeDouble_1) blitz::Array<AutoDerivative<double>, 1>: not a class template of these .i files; bind it, or use a caster
// HAND CONVERT: %template(ArrayAutoDerivativeDouble_3) std::array<AutoDerivative<double>, 3>: not a class template of these .i files; bind it, or use a caster
void init_auto_derivative(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::AutoDerivative<double>");
    nb::class_<AutoDerivative<double>> c(m, "AutoDerivativeDouble", doc());
    c.def(
        nb::new_([]() { return std::make_shared<AutoDerivative<double>>(); }));
    c.def(nb::new_([](const double& Val, const blitz::Array<double, 1>& arg1) {
            return std::make_shared<AutoDerivative<double>>(Val, arg1);
          }),
          "Val"_a, "arg1"_a);
    c.def(nb::new_([](const double& Val, int i_th, int nvars) {
            return std::make_shared<AutoDerivative<double>>(Val, i_th, nvars);
          }),
          "Val"_a, "i_th"_a, "nvars"_a);
    c.def(nb::new_([](const double& Val) {
            return std::make_shared<AutoDerivative<double>>(Val);
          }),
          "Val"_a);
    c.def(nb::new_([](const AutoDerivative<double>& D) {
            return std::make_shared<AutoDerivative<double>>(D);
          }),
          "D"_a);
    c.def(nb::new_([](const AutoDerivativeRef<double>& V) {
            return std::make_shared<AutoDerivative<double>>(V);
          }),
          "V"_a);
    c.def("__lt__",
          nb::overload_cast<const AutoDerivative<double>&>(
              &AutoDerivative<double>::operator<, nb::const_),
          "V"_a, nb::is_operator(), doc("operator<"));
    c.def("__lt__",
          nb::overload_cast<const double&>(&AutoDerivative<double>::operator<,
                                           nb::const_),
          "V"_a, nb::is_operator(), doc("operator<"));
    c.def("__eq__",
          nb::overload_cast<const AutoDerivative<double>&>(
              &AutoDerivative<double>::operator==, nb::const_),
          "V"_a, nb::is_operator(), doc("operator=="));
    c.def("__eq__",
          nb::overload_cast<const double&>(&AutoDerivative<double>::operator==,
                                           nb::const_),
          "V"_a, nb::is_operator(), doc("operator=="));
    c.def("__iadd__",
          nb::overload_cast<const AutoDerivative<double>&>(
              &AutoDerivative<double>::operator+=),
          "V"_a, nb::is_operator(), nb::rv_policy::reference_internal,
          doc("operator+="));
    c.def("__iadd__",
          nb::overload_cast<const double&>(&AutoDerivative<double>::operator+=),
          "V"_a, nb::is_operator(), nb::rv_policy::reference_internal,
          doc("operator+="));
    c.def("__isub__",
          nb::overload_cast<const AutoDerivative<double>&>(
              &AutoDerivative<double>::operator-=),
          "V"_a, nb::is_operator(), nb::rv_policy::reference_internal,
          doc("operator-="));
    c.def("__isub__",
          nb::overload_cast<const double&>(&AutoDerivative<double>::operator-=),
          "V"_a, nb::is_operator(), nb::rv_policy::reference_internal,
          doc("operator-="));
    c.def("__imul__",
          nb::overload_cast<const AutoDerivative<double>&>(
              &AutoDerivative<double>::operator*=),
          "V"_a, nb::is_operator(), nb::rv_policy::reference_internal,
          doc("operator*="));
    c.def("__imul__",
          nb::overload_cast<const double&>(&AutoDerivative<double>::operator*=),
          "V"_a, nb::is_operator(), nb::rv_policy::reference_internal,
          doc("operator*="));
    c.def("__itruediv__",
          nb::overload_cast<const AutoDerivative<double>&>(
              &AutoDerivative<double>::operator/=),
          "V"_a, nb::is_operator(), nb::rv_policy::reference_internal,
          doc("operator/="));
    c.def("__itruediv__",
          nb::overload_cast<const double&>(&AutoDerivative<double>::operator/=),
          "V"_a, nb::is_operator(), nb::rv_policy::reference_internal,
          doc("operator/="));
    c.def_prop_ro("number_variable",
                  nb::overload_cast<>(&AutoDerivative<double>::number_variable,
                                      nb::const_),
                  doc("number_variable"));
    c.def_prop_ro(
        "is_constant",
        nb::overload_cast<>(&AutoDerivative<double>::is_constant, nb::const_),
        doc("is_constant"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // HAND CONVERT: %extend  {
    //       double _value() const { return $self->value();}
    //       void _value_set(double V) { $self->value() = V;}
    //       blitz::Array<double, 1> _gradient() const { return $self->gradient();}
    //       void _gradient_set(blitz::Array<double, 1>& V) { $self->gradient().reference(V.copy());}
    //       AutoDerivative<double> __add__(const AutoDerivative<double>& Y)
    //       { return *$self + Y; }
    //       AutoDerivative<double> __add__(const double& Y)
    //       { return *$self + Y; }
    //       AutoDerivative<double> __radd__(const double& X)
    //       { return X + *$self;}
    //       AutoDerivative<double> __sub__(const AutoDerivative<double>& Y)
    //       { return *$self - Y; }
    //       AutoDerivative<double> __sub__(const double& Y)
    //       { return *$self - Y; }
    //       AutoDerivative<double> __rsub__(const double& X)
    //       { return X - *$self;}
    //       AutoDerivative<double> __mul__(const AutoDerivative<double>& Y)
    //       { return *$self * Y; }
    //       AutoDerivative<double> __mul__(const double& Y)
    //       { return *$self * Y; }
    //       AutoDerivative<double> __rmul__(const double& X)
    //       { return X * *$self;}
    //       AutoDerivative<double> __div__(const AutoDerivative<double>& Y)
    //       { return *$self / Y; }
    //       AutoDerivative<double> __div__(const double& Y)
    //       { return *$self / Y; }
    //       AutoDerivative<double> __rdiv__(const double& X)
    //       { return X / *$self;}
    //       AutoDerivative<double> __pow__(const double& X)
    //       { return std::pow(*$self,  X);}
    //       AutoDerivative<double> __rpow__(const double& X)
    //       { return std::pow(X, *$self);}
    //     }
    // HAND CONVERT: %pythoncode
    //   @property
    //   def value(self):
    //     return self._value()
    //
    //   @value.setter
    //   def value(self, val):
    //     self._value_set(val)
    //
    //   @property
    //   def gradient(self):
    //     return self._gradient()
    //
    //   @gradient.setter
    //   def gradient(self,val):
    //       self._gradient_set(val)
    //
    cxx_python_rules_nb::register_type<AutoDerivative<double>>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::AutoDerivativeRef<double>");
    nb::class_<AutoDerivativeRef<double>> c(m, "AutoDerivativeRefDouble",
                                            doc());
    c.def(nb::new_([](double& V, blitz::Array<double, 1>& arg1) {
            return std::make_shared<AutoDerivativeRef<double>>(V, arg1);
          }),
          "V"_a, "arg1"_a);
    c.def_prop_ro(
        "value",
        nb::overload_cast<>(&AutoDerivativeRef<double>::value, nb::const_),
        doc("value"));
    c.def_prop_ro(
        "gradient",
        nb::overload_cast<>(&AutoDerivativeRef<double>::gradient, nb::const_),
        doc("gradient"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<AutoDerivativeRef<double>>();
  }
  m.def("sqrt",
        static_cast<AutoDerivative<double> (*)(const AutoDerivative<double>&)>(
            &std::sqrt),
        "x"_a, cxx_python_rules_nb::doc("GeoCal::sqrt"));
  m.def("log",
        static_cast<AutoDerivative<double> (*)(const AutoDerivative<double>&)>(
            &std::log),
        "x"_a, cxx_python_rules_nb::doc("GeoCal::log"));
  m.def("log10",
        static_cast<AutoDerivative<double> (*)(const AutoDerivative<double>&)>(
            &std::log10),
        "x"_a, cxx_python_rules_nb::doc("GeoCal::log10"));
  m.def("exp",
        static_cast<AutoDerivative<double> (*)(const AutoDerivative<double>&)>(
            &std::exp),
        "x"_a, cxx_python_rules_nb::doc("GeoCal::exp"));
  m.def("sin",
        static_cast<AutoDerivative<double> (*)(const AutoDerivative<double>&)>(
            &std::sin),
        "x"_a, cxx_python_rules_nb::doc("GeoCal::sin"));
  m.def("asin",
        static_cast<AutoDerivative<double> (*)(const AutoDerivative<double>&)>(
            &std::asin),
        "x"_a, cxx_python_rules_nb::doc("GeoCal::asin"));
  m.def("cos",
        static_cast<AutoDerivative<double> (*)(const AutoDerivative<double>&)>(
            &std::cos),
        "x"_a, cxx_python_rules_nb::doc("GeoCal::cos"));
  m.def("acos",
        static_cast<AutoDerivative<double> (*)(const AutoDerivative<double>&)>(
            &std::acos),
        "x"_a, cxx_python_rules_nb::doc("GeoCal::acos"));
  m.def("tan",
        static_cast<AutoDerivative<double> (*)(const AutoDerivative<double>&)>(
            &std::tan),
        "x"_a, cxx_python_rules_nb::doc("GeoCal::tan"));
  m.def("atan",
        static_cast<AutoDerivative<double> (*)(const AutoDerivative<double>&)>(
            &std::atan),
        "x"_a, cxx_python_rules_nb::doc("GeoCal::atan"));
  nb::bind_vector<std::vector<AutoDerivative<double>>>(
      m, "vector_auto_derivative");
}
