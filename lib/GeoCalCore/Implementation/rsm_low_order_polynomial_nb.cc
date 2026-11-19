// Python bindings for rsm_low_order_polynomial.h, image_ground_connection.h, coordinate_converter.h (converted from rsm_low_order_polynomial.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm_low_order_polynomial.h"
#include "image_ground_connection.h"
#include "coordinate_converter.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rsm_low_order_polynomial(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RsmLowOrderPolynomial");
    nb::class_<RsmLowOrderPolynomial> c(m, "RsmLowOrderPolynomial", doc(),
                                        nb::dynamic_attr(),
                                        nb::is_weak_referenceable());
    c.def(nb::new_([](int Nline_fit, int Nsample_fit, int Nheight_fit,
                      bool Ignore_igc_error_in_fit) {
            return std::make_shared<RsmLowOrderPolynomial>(
                Nline_fit, Nsample_fit, Nheight_fit, Ignore_igc_error_in_fit);
          }),
          "Nline_fit"_a = 10, "Nsample_fit"_a = 10, "Nheight_fit"_a = 10,
          "Ignore_igc_error_in_fit"_a = false);
    c.def("image_coordinate",
          nb::overload_cast<double, double, double>(
              &RsmLowOrderPolynomial::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<const blitz::Array<double, 1>&,
                            const blitz::Array<double, 1>&,
                            const blitz::Array<double, 1>&>(
              &RsmLowOrderPolynomial::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<const blitz::Array<double, 2>&,
                            const blitz::Array<double, 2>&,
                            const blitz::Array<double, 2>&>(
              &RsmLowOrderPolynomial::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<const blitz::Array<double, 3>&,
                            const blitz::Array<double, 3>&,
                            const blitz::Array<double, 3>&>(
              &RsmLowOrderPolynomial::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("fit_data", &RsmLowOrderPolynomial::fit_data, "Line"_a, "Sample"_a,
          "X"_a, "Y"_a, "Z"_a, doc("fit_data"));
    c.def(
        "fit",
        [](RsmLowOrderPolynomial& self,
           const std::shared_ptr<ImageGroundConnection>& Igc,
           const CoordinateConverter& Cconv, double Min_height,
           double Max_height, int Min_line, int Max_line, int Min_sample,
           int Max_sample) -> decltype(auto) {
          return self.fit(*Igc, Cconv, Min_height, Max_height, Min_line,
                          Max_line, Min_sample, Max_sample);
        },
        "Igc"_a, "Cconv"_a, "Min_height"_a, "Max_height"_a, "Min_line"_a,
        "Max_line"_a, "Min_sample"_a, "Max_sample"_a, doc("fit"));
    c.def_prop_rw(
        "min_line",
        nb::overload_cast<>(&RsmLowOrderPolynomial::min_line, nb::const_),
        [](RsmLowOrderPolynomial& self, const int& v) { self.min_line(v); },
        doc("min_line"));
    c.def_prop_rw(
        "max_line",
        nb::overload_cast<>(&RsmLowOrderPolynomial::max_line, nb::const_),
        [](RsmLowOrderPolynomial& self, const int& v) { self.max_line(v); },
        doc("max_line"));
    c.def_prop_rw(
        "min_sample",
        nb::overload_cast<>(&RsmLowOrderPolynomial::min_sample, nb::const_),
        [](RsmLowOrderPolynomial& self, const int& v) { self.min_sample(v); },
        doc("min_sample"));
    c.def_prop_rw(
        "max_sample",
        nb::overload_cast<>(&RsmLowOrderPolynomial::max_sample, nb::const_),
        [](RsmLowOrderPolynomial& self, const int& v) { self.max_sample(v); },
        doc("max_sample"));
    c.def_prop_rw(
        "number_line_fit",
        nb::overload_cast<>(&RsmLowOrderPolynomial::number_line_fit,
                            nb::const_),
        [](RsmLowOrderPolynomial& self, const int& v) {
          self.number_line_fit(v);
        },
        doc("number_line_fit"));
    c.def_prop_rw(
        "number_sample_fit",
        nb::overload_cast<>(&RsmLowOrderPolynomial::number_sample_fit,
                            nb::const_),
        [](RsmLowOrderPolynomial& self, const int& v) {
          self.number_sample_fit(v);
        },
        doc("number_sample_fit"));
    c.def_prop_rw(
        "number_height_fit",
        nb::overload_cast<>(&RsmLowOrderPolynomial::number_height_fit,
                            nb::const_),
        [](RsmLowOrderPolynomial& self, const int& v) {
          self.number_height_fit(v);
        },
        doc("number_height_fit"));
    c.def_prop_rw(
        "ignore_igc_error_in_fit",
        nb::overload_cast<>(&RsmLowOrderPolynomial::ignore_igc_error_in_fit,
                            nb::const_),
        [](RsmLowOrderPolynomial& self, const bool& v) {
          self.ignore_igc_error_in_fit(v);
        },
        doc("ignore_igc_error_in_fit"));
    c.def_prop_ro(
        "parameter_line",
        nb::overload_cast<>(&RsmLowOrderPolynomial::parameter_line, nb::const_),
        doc("parameter_line"));
    c.def_prop_ro("parameter_sample",
                  nb::overload_cast<>(&RsmLowOrderPolynomial::parameter_sample,
                                      nb::const_),
                  doc("parameter_sample"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmLowOrderPolynomial>();
  }
}
