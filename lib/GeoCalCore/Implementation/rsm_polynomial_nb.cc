// Python bindings for rsm_polynomial.h (converted from rsm_polynomial.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm_polynomial.h"
#include <nanobind/stl/tuple.h>
#include <tuple>

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rsm_polynomial(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RsmPolynomial");
    nb::class_<RsmPolynomial> c(m, "RsmPolynomial", doc(), nb::dynamic_attr(),
                                nb::is_weak_referenceable());
    c.def(nb::new_([](int Np_x, int Np_y, int Np_z, bool Is_denominator,
                      int Max_order) {
            return std::make_shared<RsmPolynomial>(Np_x, Np_y, Np_z,
                                                   Is_denominator, Max_order);
          }),
          "Np_x"_a, "Np_y"_a, "Np_z"_a, "Is_denominator"_a = false,
          "Max_order"_a = -1);
    c.def("check_zero_crossing", &RsmPolynomial::check_zero_crossing,
          "Grid_spacing"_a = 0.01, doc("check_zero_crossing"));
    c.def(
        "min_max_on_grid",
        [](const RsmPolynomial& Self, double Grid_spacing) {
          double vmin, vmax;
          Self.min_max_on_grid(Grid_spacing, vmin, vmax);
          return std::make_tuple(vmin, vmax);
        },
        "Grid_spacing"_a = 0.01, doc("min_max_on_grid"));
    c.def("__call__",
          nb::overload_cast<double, double, double>(&RsmPolynomial::operator(),
                                                    nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("operator()"));
    c.def("__call__",
          nb::overload_cast<const blitz::Array<double, 1>&,
                            const blitz::Array<double, 1>&,
                            const blitz::Array<double, 1>&>(
              &RsmPolynomial::operator(), nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("operator()"));
    c.def("__call__",
          nb::overload_cast<const blitz::Array<double, 2>&,
                            const blitz::Array<double, 2>&,
                            const blitz::Array<double, 2>&>(
              &RsmPolynomial::operator(), nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("operator()"));
    c.def("__call__",
          nb::overload_cast<const blitz::Array<double, 3>&,
                            const blitz::Array<double, 3>&,
                            const blitz::Array<double, 3>&>(
              &RsmPolynomial::operator(), nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("operator()"));
    c.def("jacobian_fitted_coefficent",
          &RsmPolynomial::jacobian_fitted_coefficent, "X"_a, "Y"_a, "Z"_a,
          doc("jacobian_fitted_coefficent"));
    c.def("jacobian", &RsmPolynomial::jacobian, "X"_a, "Y"_a, "Z"_a,
          doc("jacobian"));
    c.def("set_rpc_coeff", &RsmPolynomial::set_rpc_coeff, "V"_a,
          doc("set_rpc_coeff"));
    c.def_prop_ro("coefficient",
                  nb::overload_cast<>(&RsmPolynomial::coefficient, nb::const_),
                  doc("coefficient"));
    c.def_prop_rw(
        "fitted_coefficent",
        nb::overload_cast<>(&RsmPolynomial::fitted_coefficent, nb::const_),
        [](RsmPolynomial& self, const blitz::Array<double, 1>& v) {
          self.fitted_coefficent(v);
        },
        doc("fitted_coefficent"));
    c.def_prop_ro(
        "is_denominator",
        nb::overload_cast<>(&RsmPolynomial::is_denominator, nb::const_),
        doc("is_denominator"));
    c.def_prop_ro("max_order",
                  nb::overload_cast<>(&RsmPolynomial::max_order, nb::const_),
                  doc("max_order"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmPolynomial>();
  }
}
