// Python bindings for geocal_time.h, look_vector.h (converted from look_vector.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_time.h"
#include "look_vector.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_look_vector(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::LookVector<double>");
    nb::class_<LookVector<double>> c(m, "LookVectorDouble", doc(),
                                     nb::dynamic_attr(),
                                     nb::is_weak_referenceable());
    c.def_prop_rw(
        "look_vector",
        [](const LookVector<double>& self) { return self.look_vector; },
        [](LookVector<double>& self, nb::handle v) {
          self.look_vector = cxx_python_rules_nb::to_std_array<double, 3>(v);
        },
        doc("look_vector"));
    c.def_prop_ro(
        "direction",
        nb::overload_cast<>(&LookVector<double>::direction, nb::const_),
        doc("direction"));
    c.def_prop_rw(
        "look_quaternion",
        nb::overload_cast<>(&LookVector<double>::look_quaternion, nb::const_),
        [](LookVector<double>& self, const boost::math::quaternion<double>& v) {
          self.look_quaternion(v);
        },
        doc("look_quaternion"));
    c.def_prop_ro("length",
                  nb::overload_cast<>(&LookVector<double>::length, nb::const_),
                  doc("length"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<LookVector<double>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs(
        "GeoCal::LookVector<GeoCal::AutoDerivative<double>>");
    nb::class_<LookVector<AutoDerivative<double>>> c(
        m, "LookVectorAutoDerivativeDouble", doc(), nb::dynamic_attr(),
        nb::is_weak_referenceable());
    c.def_prop_rw(
        "look_vector",
        [](const LookVector<AutoDerivative<double>>& self) {
          return self.look_vector;
        },
        [](LookVector<AutoDerivative<double>>& self, nb::handle v) {
          self.look_vector =
              cxx_python_rules_nb::to_std_array<AutoDerivative<double>, 3>(v);
        },
        doc("look_vector"));
    c.def_prop_ro(
        "direction",
        nb::overload_cast<>(&LookVector<AutoDerivative<double>>::direction,
                            nb::const_),
        doc("direction"));
    c.def_prop_rw(
        "look_quaternion",
        nb::overload_cast<>(
            &LookVector<AutoDerivative<double>>::look_quaternion, nb::const_),
        [](LookVector<AutoDerivative<double>>& self,
           const boost::math::quaternion<AutoDerivative<double>>& v) {
          self.look_quaternion(v);
        },
        doc("look_quaternion"));
    c.def_prop_ro("length",
                  nb::overload_cast<>(
                      &LookVector<AutoDerivative<double>>::length, nb::const_),
                  doc("length"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<LookVector<AutoDerivative<double>>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ScLookVector");
    nb::class_<ScLookVector, LookVector<double>> c(m, "ScLookVector", doc());
    c.def(nb::new_([]() { return std::make_shared<ScLookVector>(); }));
    c.def(nb::new_([](double x, double y, double z) {
            return std::make_shared<ScLookVector>(x, y, z);
          }),
          "x"_a, "y"_a, "z"_a);
    c.def(nb::new_([](const std::array<double, 3>& Lv) {
            return std::make_shared<ScLookVector>(Lv);
          }),
          "Lv"_a);
    c.def(
        "field_angle",
        [](const ScLookVector& self) {
          double out0{};
          double out1{};
          self.field_angle(out0, out1);
          return nb::make_tuple(out0, out1);
        },
        doc("field_angle"));
    c.def_static("create_from_field_angle",
                 &ScLookVector::create_from_field_angle, "Fa_x_deg"_a,
                 "Fa_y_deg"_a, doc("create_from_field_angle"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ScLookVector>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::ScLookVectorWithDerivative");
    nb::class_<ScLookVectorWithDerivative, LookVector<AutoDerivative<double>>>
        c(m, "ScLookVectorWithDerivative", doc());
    c.def(nb::new_(
        []() { return std::make_shared<ScLookVectorWithDerivative>(); }));
    c.def(nb::new_([](const AutoDerivative<double>& x,
                      const AutoDerivative<double>& y,
                      const AutoDerivative<double>& z) {
            return std::make_shared<ScLookVectorWithDerivative>(x, y, z);
          }),
          "x"_a, "y"_a, "z"_a);
    c.def(nb::new_([](const std::array<AutoDerivative<double>, 3>& Lv) {
            return std::make_shared<ScLookVectorWithDerivative>(Lv);
          }),
          "Lv"_a);
    c.def(nb::new_([](const ScLookVector& Slv) {
            return std::make_shared<ScLookVectorWithDerivative>(Slv);
          }),
          "Slv"_a);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ScLookVectorWithDerivative>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::CartesianInertialLookVector");
    nb::class_<CartesianInertialLookVector, LookVector<double>> c(
        m, "CartesianInertialLookVector", doc());
    c.def(nb::new_(
        []() { return std::make_shared<CartesianInertialLookVector>(); }));
    c.def(nb::new_([](const std::array<double, 3>& Lv) {
            return std::make_shared<CartesianInertialLookVector>(Lv);
          }),
          "Lv"_a);
    c.def(nb::new_([](double x, double y, double z) {
            return std::make_shared<CartesianInertialLookVector>(x, y, z);
          }),
          "x"_a, "y"_a, "z"_a);
    c.def(nb::new_([](const boost::math::quaternion<double>& V) {
            return std::make_shared<CartesianInertialLookVector>(V);
          }),
          "V"_a);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CartesianInertialLookVector>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs(
        "GeoCal::CartesianInertialLookVectorWithDerivative");
    nb::class_<CartesianInertialLookVectorWithDerivative,
               LookVector<AutoDerivative<double>>>
        c(m, "CartesianInertialLookVectorWithDerivative", doc());
    c.def(nb::new_([]() {
      return std::make_shared<CartesianInertialLookVectorWithDerivative>();
    }));
    c.def(nb::new_([](const std::array<AutoDerivative<double>, 3>& Lv) {
            return std::make_shared<CartesianInertialLookVectorWithDerivative>(
                Lv);
          }),
          "Lv"_a);
    c.def(nb::new_([](const AutoDerivative<double>& x,
                      const AutoDerivative<double>& y,
                      const AutoDerivative<double>& z) {
            return std::make_shared<CartesianInertialLookVectorWithDerivative>(
                x, y, z);
          }),
          "x"_a, "y"_a, "z"_a);
    c.def(
        nb::new_([](const boost::math::quaternion<AutoDerivative<double>>& V) {
          return std::make_shared<CartesianInertialLookVectorWithDerivative>(V);
        }),
        "V"_a);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<
        CartesianInertialLookVectorWithDerivative>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::DcsLookVector");
    nb::class_<DcsLookVector, LookVector<double>> c(m, "DcsLookVector", doc());
    c.def(nb::new_([]() { return std::make_shared<DcsLookVector>(); }));
    c.def(nb::new_([](double x, double y, double z) {
            return std::make_shared<DcsLookVector>(x, y, z);
          }),
          "x"_a, "y"_a, "z"_a);
    c.def(nb::new_([](const std::array<double, 3>& Lv) {
            return std::make_shared<DcsLookVector>(Lv);
          }),
          "Lv"_a);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<DcsLookVector>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::DcsLookVectorWithDerivative");
    nb::class_<DcsLookVectorWithDerivative, LookVector<AutoDerivative<double>>>
        c(m, "DcsLookVectorWithDerivative", doc());
    c.def(nb::new_(
        []() { return std::make_shared<DcsLookVectorWithDerivative>(); }));
    c.def(nb::new_([](const AutoDerivative<double>& x,
                      const AutoDerivative<double>& y,
                      const AutoDerivative<double>& z) {
            return std::make_shared<DcsLookVectorWithDerivative>(x, y, z);
          }),
          "x"_a, "y"_a, "z"_a);
    c.def(nb::new_([](const std::array<AutoDerivative<double>, 3>& Lv) {
            return std::make_shared<DcsLookVectorWithDerivative>(Lv);
          }),
          "Lv"_a);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<DcsLookVectorWithDerivative>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs(
        "GeoCal::CartesianFixedLookVectorWithDerivative");
    nb::class_<CartesianFixedLookVectorWithDerivative,
               LookVector<AutoDerivative<double>>>
        c(m, "CartesianFixedLookVectorWithDerivative", doc());
    c.def(nb::new_([]() {
      return std::make_shared<CartesianFixedLookVectorWithDerivative>();
    }));
    c.def(nb::new_([](const std::array<AutoDerivative<double>, 3>& Lv) {
            return std::make_shared<CartesianFixedLookVectorWithDerivative>(Lv);
          }),
          "Lv"_a);
    c.def(nb::new_([](const AutoDerivative<double>& x,
                      const AutoDerivative<double>& y,
                      const AutoDerivative<double>& z) {
            return std::make_shared<CartesianFixedLookVectorWithDerivative>(
                x, y, z);
          }),
          "x"_a, "y"_a, "z"_a);
    c.def(
        nb::new_([](const boost::math::quaternion<AutoDerivative<double>>& V) {
          return std::make_shared<CartesianFixedLookVectorWithDerivative>(V);
        }),
        "V"_a);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<
        CartesianFixedLookVectorWithDerivative>();
  }
}
