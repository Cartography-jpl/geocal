// Python bindings for array_ad.h (converted from array_ad.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "array_ad.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// HAND CONVERT: %pythoncode(
//   import numpy as np
//
//   def np_to_array_ad(a):
//       '''Convert a numpy array of AutoDerivatives to a ArrayAd'''
//       nvar = 0
//       for i in a.flat:
//           if(i.number_variable > 0):
//               nvar = i.number_variable
//               break
//       if(len(a.shape) == 1):
//           res = ArrayAd_double_1(a.shape[0], nvar)
//           for i1 in range(res.rows):
//               res[i1]  = a[i1]
//       elif(len(a.shape) == 2):
//           res = ArrayAd_double_2(a.shape[0], a.shape[1], nvar)
//           for i1 in range(res.rows):
//               for i2 in range(res.cols):
//                   res[i1,i2]  = a[i1, i2]
//       elif(len(a.shape) == 3):
//           res = ArrayAd_double_3(a.shape[0], a.shape[1], a.shape[2], nvar)
//           for i1 in range(res.rows):
//               for i2 in range(res.cols):
//                   for i3 in range(res.depth):
//                       res[i1,i2, i3]  = a[i1, i2, i3]
//       else:
//           raise IndexError("np_to_array_ad only implemented for dimension <= 3")
//       return res
//   )
void init_array_ad(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("ArrayAd<double, 1>");
    nb::class_<ArrayAd<double, 1>> c(m, "ArrayAd_double_1", doc());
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
    c.def("copy_raster", &ArrayAd<double, 1>::copy, doc("copy"));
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
    // HAND CONVERT: %pythoncode
    //   def __array__(self):
    //       if(1 == 1):
    //           res = np.empty([self.rows], np.object)
    //           for i1 in range(self.rows):
    //               res[i1] = self[i1]
    //       elif(1 ==2):
    //           res = np.empty([self.rows, self.cols], np.object)
    //           for i1 in range(self.rows):
    //               for i2 in range(self.cols):
    //                   res[i1,i2] = self[i1, i2]
    //       elif(1 ==3):
    //           res = np.empty([self.rows, self.cols, self.depth], np.object)
    //           for i1 in range(self.rows):
    //               for i2 in range(self.cols):
    //                   for i3 in range(self.depth):
    //                       res[i1,i2, i3] = self[i1, i2, i3]
    //       else:
    //         raise IndexError("__array__ only implemented to dimensions <= 3")
    //       return res
    //
    //   def slice_data(self, key):
    //     if not type(key) is tuple:
    //       key = (key,)
    //
    //     ad_val = self.value[key]
    //     ad_jac = self.jacobian[key + (slice(None),)]
    //
    //     num_dim = len(ad_val.shape)
    //
    //     return eval("ArrayAd_double_%d" % num_dim)(ad_val, ad_jac)
    //
    //   def __getitem__(self, index):
    //     if(1 == 1):
    //       if type(index) is slice:
    //         return self.slice_data(index)
    //       else:
    //         return self.read(index)
    //     else:
    //       if any(type(x) is slice for x in index):
    //         return self.slice_data(index)
    //       else:
    //         return self.read(*index)
    //
    //   def __setitem__(self, index, val):
    //     if(1 == 1):
    //       if type(index) is slice:
    //         raise NotImplementedError("__setitem__ can not be used for setting values to slices")
    //       self.write(index, val)
    //     else:
    //       if any(type(x) is slice for x in index):
    //         raise NotImplementedError("__setitem__ can not be used for setting values to slices")
    //       t = list(index)
    //       t.append(val)
    //       self.write(*t)
    //
    // HAND CONVERT: %extend  {
    //       AutoDerivative<double> read(int i1) const { return (*$self)(i1); }
    //       AutoDerivative<double> read(int i1, int i2) const { return (*$self)(i1, i2); }
    //       AutoDerivative<double> read(int i1, int i2, int i3) const { return (*$self)(i1, i2, i3); }
    //       AutoDerivative<double> read(int i1, int i2, int i3, int i4) const
    //       { return (*$self)(i1, i2, i3, i4); }
    //
    //       void write(int i1, const AutoDerivative<double>& V)
    //       { (*$self)(i1) = V; }
    //       void write(int i1, int i2, const AutoDerivative<double>& V)
    //       { (*$self)(i1, i2) = V; }
    //       void write(int i1, int i2, int i3, const AutoDerivative<double>& V)
    //       { (*$self)(i1, i2, i3) = V; }
    //       void write(int i1, int i2, int i3, int i4, const AutoDerivative<double>& V)
    //       { (*$self)(i1, i2, i3, i4) = V; }
    //     }
    cxx_python_rules_nb::register_type<ArrayAd<double, 1>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("ArrayAd<double, 2>");
    nb::class_<ArrayAd<double, 2>> c(m, "ArrayAd_double_2", doc());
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
    c.def("copy_raster", &ArrayAd<double, 2>::copy, doc("copy"));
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
    // HAND CONVERT: %pythoncode
    //   def __array__(self):
    //       if(2 == 1):
    //           res = np.empty([self.rows], np.object)
    //           for i1 in range(self.rows):
    //               res[i1] = self[i1]
    //       elif(2 ==2):
    //           res = np.empty([self.rows, self.cols], np.object)
    //           for i1 in range(self.rows):
    //               for i2 in range(self.cols):
    //                   res[i1,i2] = self[i1, i2]
    //       elif(2 ==3):
    //           res = np.empty([self.rows, self.cols, self.depth], np.object)
    //           for i1 in range(self.rows):
    //               for i2 in range(self.cols):
    //                   for i3 in range(self.depth):
    //                       res[i1,i2, i3] = self[i1, i2, i3]
    //       else:
    //         raise IndexError("__array__ only implemented to dimensions <= 3")
    //       return res
    //
    //   def slice_data(self, key):
    //     if not type(key) is tuple:
    //       key = (key,)
    //
    //     ad_val = self.value[key]
    //     ad_jac = self.jacobian[key + (slice(None),)]
    //
    //     num_dim = len(ad_val.shape)
    //
    //     return eval("ArrayAd_double_%d" % num_dim)(ad_val, ad_jac)
    //
    //   def __getitem__(self, index):
    //     if(2 == 1):
    //       if type(index) is slice:
    //         return self.slice_data(index)
    //       else:
    //         return self.read(index)
    //     else:
    //       if any(type(x) is slice for x in index):
    //         return self.slice_data(index)
    //       else:
    //         return self.read(*index)
    //
    //   def __setitem__(self, index, val):
    //     if(2 == 1):
    //       if type(index) is slice:
    //         raise NotImplementedError("__setitem__ can not be used for setting values to slices")
    //       self.write(index, val)
    //     else:
    //       if any(type(x) is slice for x in index):
    //         raise NotImplementedError("__setitem__ can not be used for setting values to slices")
    //       t = list(index)
    //       t.append(val)
    //       self.write(*t)
    //
    // HAND CONVERT: %extend  {
    //       AutoDerivative<double> read(int i1) const { return (*$self)(i1); }
    //       AutoDerivative<double> read(int i1, int i2) const { return (*$self)(i1, i2); }
    //       AutoDerivative<double> read(int i1, int i2, int i3) const { return (*$self)(i1, i2, i3); }
    //       AutoDerivative<double> read(int i1, int i2, int i3, int i4) const
    //       { return (*$self)(i1, i2, i3, i4); }
    //
    //       void write(int i1, const AutoDerivative<double>& V)
    //       { (*$self)(i1) = V; }
    //       void write(int i1, int i2, const AutoDerivative<double>& V)
    //       { (*$self)(i1, i2) = V; }
    //       void write(int i1, int i2, int i3, const AutoDerivative<double>& V)
    //       { (*$self)(i1, i2, i3) = V; }
    //       void write(int i1, int i2, int i3, int i4, const AutoDerivative<double>& V)
    //       { (*$self)(i1, i2, i3, i4) = V; }
    //     }
    cxx_python_rules_nb::register_type<ArrayAd<double, 2>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("ArrayAd<double, 3>");
    nb::class_<ArrayAd<double, 3>> c(m, "ArrayAd_double_3", doc());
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
    c.def("copy_raster", &ArrayAd<double, 3>::copy, doc("copy"));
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
    // HAND CONVERT: %pythoncode
    //   def __array__(self):
    //       if(3 == 1):
    //           res = np.empty([self.rows], np.object)
    //           for i1 in range(self.rows):
    //               res[i1] = self[i1]
    //       elif(3 ==2):
    //           res = np.empty([self.rows, self.cols], np.object)
    //           for i1 in range(self.rows):
    //               for i2 in range(self.cols):
    //                   res[i1,i2] = self[i1, i2]
    //       elif(3 ==3):
    //           res = np.empty([self.rows, self.cols, self.depth], np.object)
    //           for i1 in range(self.rows):
    //               for i2 in range(self.cols):
    //                   for i3 in range(self.depth):
    //                       res[i1,i2, i3] = self[i1, i2, i3]
    //       else:
    //         raise IndexError("__array__ only implemented to dimensions <= 3")
    //       return res
    //
    //   def slice_data(self, key):
    //     if not type(key) is tuple:
    //       key = (key,)
    //
    //     ad_val = self.value[key]
    //     ad_jac = self.jacobian[key + (slice(None),)]
    //
    //     num_dim = len(ad_val.shape)
    //
    //     return eval("ArrayAd_double_%d" % num_dim)(ad_val, ad_jac)
    //
    //   def __getitem__(self, index):
    //     if(3 == 1):
    //       if type(index) is slice:
    //         return self.slice_data(index)
    //       else:
    //         return self.read(index)
    //     else:
    //       if any(type(x) is slice for x in index):
    //         return self.slice_data(index)
    //       else:
    //         return self.read(*index)
    //
    //   def __setitem__(self, index, val):
    //     if(3 == 1):
    //       if type(index) is slice:
    //         raise NotImplementedError("__setitem__ can not be used for setting values to slices")
    //       self.write(index, val)
    //     else:
    //       if any(type(x) is slice for x in index):
    //         raise NotImplementedError("__setitem__ can not be used for setting values to slices")
    //       t = list(index)
    //       t.append(val)
    //       self.write(*t)
    //
    // HAND CONVERT: %extend  {
    //       AutoDerivative<double> read(int i1) const { return (*$self)(i1); }
    //       AutoDerivative<double> read(int i1, int i2) const { return (*$self)(i1, i2); }
    //       AutoDerivative<double> read(int i1, int i2, int i3) const { return (*$self)(i1, i2, i3); }
    //       AutoDerivative<double> read(int i1, int i2, int i3, int i4) const
    //       { return (*$self)(i1, i2, i3, i4); }
    //
    //       void write(int i1, const AutoDerivative<double>& V)
    //       { (*$self)(i1) = V; }
    //       void write(int i1, int i2, const AutoDerivative<double>& V)
    //       { (*$self)(i1, i2) = V; }
    //       void write(int i1, int i2, int i3, const AutoDerivative<double>& V)
    //       { (*$self)(i1, i2, i3) = V; }
    //       void write(int i1, int i2, int i3, int i4, const AutoDerivative<double>& V)
    //       { (*$self)(i1, i2, i3, i4) = V; }
    //     }
    cxx_python_rules_nb::register_type<ArrayAd<double, 3>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("ArrayAd<double, 4>");
    nb::class_<ArrayAd<double, 4>> c(m, "ArrayAd_double_4", doc());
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
    c.def("copy_raster", &ArrayAd<double, 4>::copy, doc("copy"));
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
    // HAND CONVERT: %pythoncode
    //   def __array__(self):
    //       if(4 == 1):
    //           res = np.empty([self.rows], np.object)
    //           for i1 in range(self.rows):
    //               res[i1] = self[i1]
    //       elif(4 ==2):
    //           res = np.empty([self.rows, self.cols], np.object)
    //           for i1 in range(self.rows):
    //               for i2 in range(self.cols):
    //                   res[i1,i2] = self[i1, i2]
    //       elif(4 ==3):
    //           res = np.empty([self.rows, self.cols, self.depth], np.object)
    //           for i1 in range(self.rows):
    //               for i2 in range(self.cols):
    //                   for i3 in range(self.depth):
    //                       res[i1,i2, i3] = self[i1, i2, i3]
    //       else:
    //         raise IndexError("__array__ only implemented to dimensions <= 3")
    //       return res
    //
    //   def slice_data(self, key):
    //     if not type(key) is tuple:
    //       key = (key,)
    //
    //     ad_val = self.value[key]
    //     ad_jac = self.jacobian[key + (slice(None),)]
    //
    //     num_dim = len(ad_val.shape)
    //
    //     return eval("ArrayAd_double_%d" % num_dim)(ad_val, ad_jac)
    //
    //   def __getitem__(self, index):
    //     if(4 == 1):
    //       if type(index) is slice:
    //         return self.slice_data(index)
    //       else:
    //         return self.read(index)
    //     else:
    //       if any(type(x) is slice for x in index):
    //         return self.slice_data(index)
    //       else:
    //         return self.read(*index)
    //
    //   def __setitem__(self, index, val):
    //     if(4 == 1):
    //       if type(index) is slice:
    //         raise NotImplementedError("__setitem__ can not be used for setting values to slices")
    //       self.write(index, val)
    //     else:
    //       if any(type(x) is slice for x in index):
    //         raise NotImplementedError("__setitem__ can not be used for setting values to slices")
    //       t = list(index)
    //       t.append(val)
    //       self.write(*t)
    //
    // HAND CONVERT: %extend  {
    //       AutoDerivative<double> read(int i1) const { return (*$self)(i1); }
    //       AutoDerivative<double> read(int i1, int i2) const { return (*$self)(i1, i2); }
    //       AutoDerivative<double> read(int i1, int i2, int i3) const { return (*$self)(i1, i2, i3); }
    //       AutoDerivative<double> read(int i1, int i2, int i3, int i4) const
    //       { return (*$self)(i1, i2, i3, i4); }
    //
    //       void write(int i1, const AutoDerivative<double>& V)
    //       { (*$self)(i1) = V; }
    //       void write(int i1, int i2, const AutoDerivative<double>& V)
    //       { (*$self)(i1, i2) = V; }
    //       void write(int i1, int i2, int i3, const AutoDerivative<double>& V)
    //       { (*$self)(i1, i2, i3) = V; }
    //       void write(int i1, int i2, int i3, int i4, const AutoDerivative<double>& V)
    //       { (*$self)(i1, i2, i3, i4) = V; }
    //     }
    cxx_python_rules_nb::register_type<ArrayAd<double, 4>>();
  }
}
