// Python bindings for array_ad.h (converted from array_ad.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "array_ad.h"
#include <array>
#include <string>

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// array_ad.i's %pythoncode (np_to_array_ad, and __array__, __getitem__,
// __setitem__, slice_data of each class): python/geocal/binding_extension.py.

// read and write check the index, as a python sequence does (IndexError);
// ArrayAd's operator() doesn't.
namespace {
template<int D>
void check_index(const ArrayAd<double, D>& A,
                 const std::array<int, static_cast<std::size_t>(D)>& I)
{
  for(int k = 0; k < D; ++k)
    if(I[static_cast<std::size_t>(k)] < 0 ||
       I[static_cast<std::size_t>(k)] >= A.value().extent(k))
      throw nb::index_error(
          ("ArrayAd index " + std::to_string(I[static_cast<std::size_t>(k)]) +
           " out of range for dimension " + std::to_string(k) + " of size " +
           std::to_string(A.value().extent(k)))
              .c_str());
}
} // namespace

void init_array_ad(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("ArrayAd<double, 1>");
    nb::class_<ArrayAd<double, 1>> c(m, "ArrayAd_double_1", doc(),
                                     nb::dynamic_attr(),
                                     nb::is_weak_referenceable());
    c.def(nb::new_([](const blitz::Array<AutoDerivative<double>, 1>& V) {
            return std::make_shared<ArrayAd<double, 1>>(V);
          }),
          "V"_a);
    c.def(nb::new_([](int n1, int nvar) {
            return std::make_shared<ArrayAd<double, 1>>(n1, nvar);
          }),
          "n1"_a, "nvar"_a);
    c.def(nb::new_([](int n1, int n2, int nvar) {
            return std::make_shared<ArrayAd<double, 1>>(n1, n2, nvar);
          }),
          "n1"_a, "n2"_a, "nvar"_a);
    c.def(nb::new_([](int n1, int n2, int n3, int nvar) {
            return std::make_shared<ArrayAd<double, 1>>(n1, n2, n3, nvar);
          }),
          "n1"_a, "n2"_a, "n3"_a, "nvar"_a);
    c.def(nb::new_([](int n1, int n2, int n3, int n4, int nvar) {
            return std::make_shared<ArrayAd<double, 1>>(n1, n2, n3, n4, nvar);
          }),
          "n1"_a, "n2"_a, "n3"_a, "n4"_a, "nvar"_a);
    c.def(nb::new_([](int n1, int n2, int n3, int n4, int n5, int nvar) {
            return std::make_shared<ArrayAd<double, 1>>(n1, n2, n3, n4, n5,
                                                        nvar);
          }),
          "n1"_a, "n2"_a, "n3"_a, "n4"_a, "n5"_a, "nvar"_a);
    c.def(nb::new_([](const blitz::Array<double, 1>& arg0,
                      const blitz::Array<double, 2>& arg1, bool Is_const) {
            return std::make_shared<ArrayAd<double, 1>>(arg0, arg1, Is_const);
          }),
          "arg0"_a, "arg1"_a, "Is_const"_a = false);
    c.def(nb::new_([](const blitz::Array<double, 1>& arg0) {
            return std::make_shared<ArrayAd<double, 1>>(arg0);
          }),
          "arg0"_a);
    c.def("resize_number_variable", &ArrayAd<double, 1>::resize_number_variable,
          "nvar"_a, doc("resize_number_variable"));
    c.def("resize", nb::overload_cast<int, int>(&ArrayAd<double, 1>::resize),
          "n1"_a, "nvar"_a, doc("resize"));
    c.def("resize",
          nb::overload_cast<int, int, int>(&ArrayAd<double, 1>::resize), "n1"_a,
          "n2"_a, "nvar"_a, doc("resize"));
    c.def("resize",
          nb::overload_cast<int, int, int, int>(&ArrayAd<double, 1>::resize),
          "n1"_a, "n2"_a, "n3"_a, "nvar"_a, doc("resize"));
    c.def(
        "resize",
        nb::overload_cast<int, int, int, int, int>(&ArrayAd<double, 1>::resize),
        "n1"_a, "n2"_a, "n3"_a, "n4"_a, "nvar"_a, doc("resize"));
    c.def("resize",
          nb::overload_cast<int, int, int, int, int, int>(
              &ArrayAd<double, 1>::resize),
          "n1"_a, "n2"_a, "n3"_a, "n4"_a, "n5"_a, "nvar"_a, doc("resize"));
    c.def("reference", &ArrayAd<double, 1>::reference, "V"_a, doc("reference"));
    c.def("copy", &ArrayAd<double, 1>::copy, doc("copy"));
    c.def_prop_ro("value",
                  nb::overload_cast<>(&ArrayAd<double, 1>::value, nb::const_),
                  doc("value"));
    c.def_prop_ro(
        "jacobian",
        nb::overload_cast<>(&ArrayAd<double, 1>::jacobian, nb::const_),
        doc("jacobian"));
    c.def_prop_ro("rows",
                  nb::overload_cast<>(&ArrayAd<double, 1>::rows, nb::const_),
                  doc("rows"));
    c.def_prop_ro("cols",
                  nb::overload_cast<>(&ArrayAd<double, 1>::cols, nb::const_),
                  doc("cols"));
    c.def_prop_ro("depth",
                  nb::overload_cast<>(&ArrayAd<double, 1>::depth, nb::const_),
                  doc("depth"));
    c.def_prop_ro(
        "is_constant",
        nb::overload_cast<>(&ArrayAd<double, 1>::is_constant, nb::const_),
        doc("is_constant"));
    c.def_prop_ro(
        "number_variable",
        nb::overload_cast<>(&ArrayAd<double, 1>::number_variable, nb::const_),
        doc("number_variable"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The %extend of array_ad.i (rank 1).
    c.def(
        "read",
        [](const ArrayAd<double, 1>& self, int i1) {
          check_index<1>(self, {i1});
          return self(i1);
        },
        "i1"_a);
    c.def(
        "write",
        [](ArrayAd<double, 1>& self, int i1, const AutoDerivative<double>& V) {
          check_index<1>(self, {i1});
          self(i1) = V;
        },
        "i1"_a, "V"_a);
    cxx_python_rules_nb::register_type<ArrayAd<double, 1>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("ArrayAd<double, 2>");
    nb::class_<ArrayAd<double, 2>> c(m, "ArrayAd_double_2", doc(),
                                     nb::dynamic_attr(),
                                     nb::is_weak_referenceable());
    c.def(nb::new_([](const blitz::Array<AutoDerivative<double>, 2>& V) {
            return std::make_shared<ArrayAd<double, 2>>(V);
          }),
          "V"_a);
    c.def(nb::new_([](int n1, int nvar) {
            return std::make_shared<ArrayAd<double, 2>>(n1, nvar);
          }),
          "n1"_a, "nvar"_a);
    c.def(nb::new_([](int n1, int n2, int nvar) {
            return std::make_shared<ArrayAd<double, 2>>(n1, n2, nvar);
          }),
          "n1"_a, "n2"_a, "nvar"_a);
    c.def(nb::new_([](int n1, int n2, int n3, int nvar) {
            return std::make_shared<ArrayAd<double, 2>>(n1, n2, n3, nvar);
          }),
          "n1"_a, "n2"_a, "n3"_a, "nvar"_a);
    c.def(nb::new_([](int n1, int n2, int n3, int n4, int nvar) {
            return std::make_shared<ArrayAd<double, 2>>(n1, n2, n3, n4, nvar);
          }),
          "n1"_a, "n2"_a, "n3"_a, "n4"_a, "nvar"_a);
    c.def(nb::new_([](int n1, int n2, int n3, int n4, int n5, int nvar) {
            return std::make_shared<ArrayAd<double, 2>>(n1, n2, n3, n4, n5,
                                                        nvar);
          }),
          "n1"_a, "n2"_a, "n3"_a, "n4"_a, "n5"_a, "nvar"_a);
    c.def(nb::new_([](const blitz::Array<double, 2>& arg0,
                      const blitz::Array<double, 3>& arg1, bool Is_const) {
            return std::make_shared<ArrayAd<double, 2>>(arg0, arg1, Is_const);
          }),
          "arg0"_a, "arg1"_a, "Is_const"_a = false);
    c.def(nb::new_([](const blitz::Array<double, 2>& arg0) {
            return std::make_shared<ArrayAd<double, 2>>(arg0);
          }),
          "arg0"_a);
    c.def("resize_number_variable", &ArrayAd<double, 2>::resize_number_variable,
          "nvar"_a, doc("resize_number_variable"));
    c.def("resize", nb::overload_cast<int, int>(&ArrayAd<double, 2>::resize),
          "n1"_a, "nvar"_a, doc("resize"));
    c.def("resize",
          nb::overload_cast<int, int, int>(&ArrayAd<double, 2>::resize), "n1"_a,
          "n2"_a, "nvar"_a, doc("resize"));
    c.def("resize",
          nb::overload_cast<int, int, int, int>(&ArrayAd<double, 2>::resize),
          "n1"_a, "n2"_a, "n3"_a, "nvar"_a, doc("resize"));
    c.def(
        "resize",
        nb::overload_cast<int, int, int, int, int>(&ArrayAd<double, 2>::resize),
        "n1"_a, "n2"_a, "n3"_a, "n4"_a, "nvar"_a, doc("resize"));
    c.def("resize",
          nb::overload_cast<int, int, int, int, int, int>(
              &ArrayAd<double, 2>::resize),
          "n1"_a, "n2"_a, "n3"_a, "n4"_a, "n5"_a, "nvar"_a, doc("resize"));
    c.def("reference", &ArrayAd<double, 2>::reference, "V"_a, doc("reference"));
    c.def("copy", &ArrayAd<double, 2>::copy, doc("copy"));
    c.def_prop_ro("value",
                  nb::overload_cast<>(&ArrayAd<double, 2>::value, nb::const_),
                  doc("value"));
    c.def_prop_ro(
        "jacobian",
        nb::overload_cast<>(&ArrayAd<double, 2>::jacobian, nb::const_),
        doc("jacobian"));
    c.def_prop_ro("rows",
                  nb::overload_cast<>(&ArrayAd<double, 2>::rows, nb::const_),
                  doc("rows"));
    c.def_prop_ro("cols",
                  nb::overload_cast<>(&ArrayAd<double, 2>::cols, nb::const_),
                  doc("cols"));
    c.def_prop_ro("depth",
                  nb::overload_cast<>(&ArrayAd<double, 2>::depth, nb::const_),
                  doc("depth"));
    c.def_prop_ro(
        "is_constant",
        nb::overload_cast<>(&ArrayAd<double, 2>::is_constant, nb::const_),
        doc("is_constant"));
    c.def_prop_ro(
        "number_variable",
        nb::overload_cast<>(&ArrayAd<double, 2>::number_variable, nb::const_),
        doc("number_variable"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The %extend of array_ad.i (rank 2).
    c.def(
        "read",
        [](const ArrayAd<double, 2>& self, int i1, int i2) {
          check_index<2>(self, {i1, i2});
          return self(i1, i2);
        },
        "i1"_a, "i2"_a);
    c.def(
        "write",
        [](ArrayAd<double, 2>& self, int i1, int i2,
           const AutoDerivative<double>& V) {
          check_index<2>(self, {i1, i2});
          self(i1, i2) = V;
        },
        "i1"_a, "i2"_a, "V"_a);
    cxx_python_rules_nb::register_type<ArrayAd<double, 2>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("ArrayAd<double, 3>");
    nb::class_<ArrayAd<double, 3>> c(m, "ArrayAd_double_3", doc(),
                                     nb::dynamic_attr(),
                                     nb::is_weak_referenceable());
    c.def(nb::new_([](const blitz::Array<AutoDerivative<double>, 3>& V) {
            return std::make_shared<ArrayAd<double, 3>>(V);
          }),
          "V"_a);
    c.def(nb::new_([](int n1, int nvar) {
            return std::make_shared<ArrayAd<double, 3>>(n1, nvar);
          }),
          "n1"_a, "nvar"_a);
    c.def(nb::new_([](int n1, int n2, int nvar) {
            return std::make_shared<ArrayAd<double, 3>>(n1, n2, nvar);
          }),
          "n1"_a, "n2"_a, "nvar"_a);
    c.def(nb::new_([](int n1, int n2, int n3, int nvar) {
            return std::make_shared<ArrayAd<double, 3>>(n1, n2, n3, nvar);
          }),
          "n1"_a, "n2"_a, "n3"_a, "nvar"_a);
    c.def(nb::new_([](int n1, int n2, int n3, int n4, int nvar) {
            return std::make_shared<ArrayAd<double, 3>>(n1, n2, n3, n4, nvar);
          }),
          "n1"_a, "n2"_a, "n3"_a, "n4"_a, "nvar"_a);
    c.def(nb::new_([](int n1, int n2, int n3, int n4, int n5, int nvar) {
            return std::make_shared<ArrayAd<double, 3>>(n1, n2, n3, n4, n5,
                                                        nvar);
          }),
          "n1"_a, "n2"_a, "n3"_a, "n4"_a, "n5"_a, "nvar"_a);
    c.def(nb::new_([](const blitz::Array<double, 3>& arg0,
                      const blitz::Array<double, 4>& arg1, bool Is_const) {
            return std::make_shared<ArrayAd<double, 3>>(arg0, arg1, Is_const);
          }),
          "arg0"_a, "arg1"_a, "Is_const"_a = false);
    c.def(nb::new_([](const blitz::Array<double, 3>& arg0) {
            return std::make_shared<ArrayAd<double, 3>>(arg0);
          }),
          "arg0"_a);
    c.def("resize_number_variable", &ArrayAd<double, 3>::resize_number_variable,
          "nvar"_a, doc("resize_number_variable"));
    c.def("resize", nb::overload_cast<int, int>(&ArrayAd<double, 3>::resize),
          "n1"_a, "nvar"_a, doc("resize"));
    c.def("resize",
          nb::overload_cast<int, int, int>(&ArrayAd<double, 3>::resize), "n1"_a,
          "n2"_a, "nvar"_a, doc("resize"));
    c.def("resize",
          nb::overload_cast<int, int, int, int>(&ArrayAd<double, 3>::resize),
          "n1"_a, "n2"_a, "n3"_a, "nvar"_a, doc("resize"));
    c.def(
        "resize",
        nb::overload_cast<int, int, int, int, int>(&ArrayAd<double, 3>::resize),
        "n1"_a, "n2"_a, "n3"_a, "n4"_a, "nvar"_a, doc("resize"));
    c.def("resize",
          nb::overload_cast<int, int, int, int, int, int>(
              &ArrayAd<double, 3>::resize),
          "n1"_a, "n2"_a, "n3"_a, "n4"_a, "n5"_a, "nvar"_a, doc("resize"));
    c.def("reference", &ArrayAd<double, 3>::reference, "V"_a, doc("reference"));
    c.def("copy", &ArrayAd<double, 3>::copy, doc("copy"));
    c.def_prop_ro("value",
                  nb::overload_cast<>(&ArrayAd<double, 3>::value, nb::const_),
                  doc("value"));
    c.def_prop_ro(
        "jacobian",
        nb::overload_cast<>(&ArrayAd<double, 3>::jacobian, nb::const_),
        doc("jacobian"));
    c.def_prop_ro("rows",
                  nb::overload_cast<>(&ArrayAd<double, 3>::rows, nb::const_),
                  doc("rows"));
    c.def_prop_ro("cols",
                  nb::overload_cast<>(&ArrayAd<double, 3>::cols, nb::const_),
                  doc("cols"));
    c.def_prop_ro("depth",
                  nb::overload_cast<>(&ArrayAd<double, 3>::depth, nb::const_),
                  doc("depth"));
    c.def_prop_ro(
        "is_constant",
        nb::overload_cast<>(&ArrayAd<double, 3>::is_constant, nb::const_),
        doc("is_constant"));
    c.def_prop_ro(
        "number_variable",
        nb::overload_cast<>(&ArrayAd<double, 3>::number_variable, nb::const_),
        doc("number_variable"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The %extend of array_ad.i (rank 3).
    c.def(
        "read",
        [](const ArrayAd<double, 3>& self, int i1, int i2, int i3) {
          check_index<3>(self, {i1, i2, i3});
          return self(i1, i2, i3);
        },
        "i1"_a, "i2"_a, "i3"_a);
    c.def(
        "write",
        [](ArrayAd<double, 3>& self, int i1, int i2, int i3,
           const AutoDerivative<double>& V) {
          check_index<3>(self, {i1, i2, i3});
          self(i1, i2, i3) = V;
        },
        "i1"_a, "i2"_a, "i3"_a, "V"_a);
    cxx_python_rules_nb::register_type<ArrayAd<double, 3>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("ArrayAd<double, 4>");
    nb::class_<ArrayAd<double, 4>> c(m, "ArrayAd_double_4", doc(),
                                     nb::dynamic_attr(),
                                     nb::is_weak_referenceable());
    c.def(nb::new_([](const blitz::Array<AutoDerivative<double>, 4>& V) {
            return std::make_shared<ArrayAd<double, 4>>(V);
          }),
          "V"_a);
    c.def(nb::new_([](int n1, int nvar) {
            return std::make_shared<ArrayAd<double, 4>>(n1, nvar);
          }),
          "n1"_a, "nvar"_a);
    c.def(nb::new_([](int n1, int n2, int nvar) {
            return std::make_shared<ArrayAd<double, 4>>(n1, n2, nvar);
          }),
          "n1"_a, "n2"_a, "nvar"_a);
    c.def(nb::new_([](int n1, int n2, int n3, int nvar) {
            return std::make_shared<ArrayAd<double, 4>>(n1, n2, n3, nvar);
          }),
          "n1"_a, "n2"_a, "n3"_a, "nvar"_a);
    c.def(nb::new_([](int n1, int n2, int n3, int n4, int nvar) {
            return std::make_shared<ArrayAd<double, 4>>(n1, n2, n3, n4, nvar);
          }),
          "n1"_a, "n2"_a, "n3"_a, "n4"_a, "nvar"_a);
    c.def(nb::new_([](int n1, int n2, int n3, int n4, int n5, int nvar) {
            return std::make_shared<ArrayAd<double, 4>>(n1, n2, n3, n4, n5,
                                                        nvar);
          }),
          "n1"_a, "n2"_a, "n3"_a, "n4"_a, "n5"_a, "nvar"_a);
    c.def(nb::new_([](const blitz::Array<double, 4>& arg0,
                      const blitz::Array<double, 5>& arg1, bool Is_const) {
            return std::make_shared<ArrayAd<double, 4>>(arg0, arg1, Is_const);
          }),
          "arg0"_a, "arg1"_a, "Is_const"_a = false);
    c.def(nb::new_([](const blitz::Array<double, 4>& arg0) {
            return std::make_shared<ArrayAd<double, 4>>(arg0);
          }),
          "arg0"_a);
    c.def("resize_number_variable", &ArrayAd<double, 4>::resize_number_variable,
          "nvar"_a, doc("resize_number_variable"));
    c.def("resize", nb::overload_cast<int, int>(&ArrayAd<double, 4>::resize),
          "n1"_a, "nvar"_a, doc("resize"));
    c.def("resize",
          nb::overload_cast<int, int, int>(&ArrayAd<double, 4>::resize), "n1"_a,
          "n2"_a, "nvar"_a, doc("resize"));
    c.def("resize",
          nb::overload_cast<int, int, int, int>(&ArrayAd<double, 4>::resize),
          "n1"_a, "n2"_a, "n3"_a, "nvar"_a, doc("resize"));
    c.def(
        "resize",
        nb::overload_cast<int, int, int, int, int>(&ArrayAd<double, 4>::resize),
        "n1"_a, "n2"_a, "n3"_a, "n4"_a, "nvar"_a, doc("resize"));
    c.def("resize",
          nb::overload_cast<int, int, int, int, int, int>(
              &ArrayAd<double, 4>::resize),
          "n1"_a, "n2"_a, "n3"_a, "n4"_a, "n5"_a, "nvar"_a, doc("resize"));
    c.def("reference", &ArrayAd<double, 4>::reference, "V"_a, doc("reference"));
    c.def("copy", &ArrayAd<double, 4>::copy, doc("copy"));
    c.def_prop_ro("value",
                  nb::overload_cast<>(&ArrayAd<double, 4>::value, nb::const_),
                  doc("value"));
    c.def_prop_ro(
        "jacobian",
        nb::overload_cast<>(&ArrayAd<double, 4>::jacobian, nb::const_),
        doc("jacobian"));
    c.def_prop_ro("rows",
                  nb::overload_cast<>(&ArrayAd<double, 4>::rows, nb::const_),
                  doc("rows"));
    c.def_prop_ro("cols",
                  nb::overload_cast<>(&ArrayAd<double, 4>::cols, nb::const_),
                  doc("cols"));
    c.def_prop_ro("depth",
                  nb::overload_cast<>(&ArrayAd<double, 4>::depth, nb::const_),
                  doc("depth"));
    c.def_prop_ro(
        "is_constant",
        nb::overload_cast<>(&ArrayAd<double, 4>::is_constant, nb::const_),
        doc("is_constant"));
    c.def_prop_ro(
        "number_variable",
        nb::overload_cast<>(&ArrayAd<double, 4>::number_variable, nb::const_),
        doc("number_variable"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The %extend of array_ad.i (rank 4).
    c.def(
        "read",
        [](const ArrayAd<double, 4>& self, int i1, int i2, int i3, int i4) {
          check_index<4>(self, {i1, i2, i3, i4});
          return self(i1, i2, i3, i4);
        },
        "i1"_a, "i2"_a, "i3"_a, "i4"_a);
    c.def(
        "write",
        [](ArrayAd<double, 4>& self, int i1, int i2, int i3, int i4,
           const AutoDerivative<double>& V) {
          check_index<4>(self, {i1, i2, i3, i4});
          self(i1, i2, i3, i4) = V;
        },
        "i1"_a, "i2"_a, "i3"_a, "i4"_a, "V"_a);
    cxx_python_rules_nb::register_type<ArrayAd<double, 4>>();
  }
}
