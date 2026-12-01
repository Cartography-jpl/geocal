// Python bindings for rsm_rational_polynomial.h, geocal_rpc.h, image_ground_connection.h, coordinate_converter.h (converted from rsm_rational_polynomial.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm_rational_polynomial.h"
#include "geocal_rpc.h"
#include "image_ground_connection.h"
#include "coordinate_converter.h"
#include "rational_fit.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rsm_rational_polynomial(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RsmRationalPolynomial");
    nb::class_<RsmRationalPolynomial, RsmBase> c(m, "RsmRationalPolynomial",
                                                 doc());
    c.def(
        nb::new_([](int Np_x, int Np_y, int Np_z, int Dp_x, int Dp_y, int Dp_z,
                    int N_max_order, int D_max_order, int Nline_fit,
                    int Nsample_fit, int Nheight_fit, int Nsecond_pass_fit,
                    bool Ignore_igc_error_in_fit, int Row_section_number,
                    int Col_section_number, const std::string& Image_identifier,
                    const std::string& Rsm_support_data_edition) {
          return std::make_shared<RsmRationalPolynomial>(
              Np_x, Np_y, Np_z, Dp_x, Dp_y, Dp_z, N_max_order, D_max_order,
              Nline_fit, Nsample_fit, Nheight_fit, Nsecond_pass_fit,
              Ignore_igc_error_in_fit, Row_section_number, Col_section_number,
              Image_identifier, Rsm_support_data_edition);
        }),
        "Np_x"_a, "Np_y"_a, "Np_z"_a, "Dp_x"_a, "Dp_y"_a, "Dp_z"_a,
        "N_max_order"_a = -1, "D_max_order"_a = -1, "Nline_fit"_a = 20,
        "Nsample_fit"_a = 20, "Nheight_fit"_a = 20, "Nsecond_pass_fit"_a = 20,
        "Ignore_igc_error_in_fit"_a = false, "Row_section_number"_a = 1,
        "Col_section_number"_a = 1, "Image_identifier"_a = "",
        "Rsm_support_data_edition"_a = "fake-1");
    c.def_ro_static("denominator_tolerance",
                    &RsmRationalPolynomial::denominator_tolerance);
    c.def("image_coordinate",
          nb::overload_cast<double, double, double>(
              &RsmRationalPolynomial::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<const blitz::Array<double, 1>&,
                            const blitz::Array<double, 1>&,
                            const blitz::Array<double, 1>&>(
              &RsmRationalPolynomial::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<const blitz::Array<double, 2>&,
                            const blitz::Array<double, 2>&,
                            const blitz::Array<double, 2>&>(
              &RsmRationalPolynomial::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<const blitz::Array<double, 3>&,
                            const blitz::Array<double, 3>&,
                            const blitz::Array<double, 3>&>(
              &RsmRationalPolynomial::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("set_rpc_coeff", &RsmRationalPolynomial::set_rpc_coeff, "R"_a,
          doc("set_rpc_coeff"));
    c.def("fit_offset_and_scale", &RsmRationalPolynomial::fit_offset_and_scale,
          "Min_line"_a, "Max_line"_a, "Min_sample"_a, "Max_sample"_a, "Min_x"_a,
          "Max_x"_a, "Min_y"_a, "Max_y"_a, "Min_z"_a, "Max_z"_a,
          doc("fit_offset_and_scale"));
    c.def("fit_data",
          nb::overload_cast<
              const std::vector<double>&, const std::vector<double>&,
              const std::vector<double>&, const std::vector<double>&,
              const std::vector<double>&>(&RsmRationalPolynomial::fit_data),
          "Line"_a, "Sample"_a, "X"_a, "Y"_a, "Z"_a, doc("fit_data"));
    c.def("fit_conditioning", &RsmRationalPolynomial::fit_conditioning,
          "Line"_a, "Sample"_a, "X"_a, "Y"_a, "Z"_a, "Regularized"_a = false,
          doc("fit_conditioning"));
    c.def("fit_data",
          nb::overload_cast<const blitz::Array<double, 2>&, int, int, int, int>(
              &RsmRationalPolynomial::fit_data),
          "Data"_a, "Min_line"_a, "Max_line"_a, "Min_sample"_a, "Max_sample"_a,
          doc("fit_data"));
    c.def(
        "fit",
        [](RsmRationalPolynomial& self,
           const std::shared_ptr<ImageGroundConnection>& Igc,
           const CoordinateConverter& Cconv, double Min_height,
           double Max_height, int Min_line, int Max_line, int Min_sample,
           int Max_sample, std::optional<double> Max_error) -> decltype(auto) {
          return self.fit(*Igc, Cconv, Min_height, Max_height, Min_line,
                          Max_line, Min_sample, Max_sample, Max_error);
        },
        "Igc"_a, "Cconv"_a, "Min_height"_a, "Max_height"_a, "Min_line"_a,
        "Max_line"_a, "Min_sample"_a, "Max_sample"_a, "Max_error"_a = 1.0,
        doc("fit"));
    c.def("image_coordinate_jacobian",
          &RsmRationalPolynomial::image_coordinate_jacobian, "X"_a, "Y"_a,
          "Z"_a, doc("image_coordinate_jacobian"));
    c.def("tre_string", &RsmRationalPolynomial::tre_string, doc("tre_string"));
    c.def_static("read_tre_string", &RsmRationalPolynomial::read_tre_string,
                 "Tre_in"_a, doc("read_tre_string"));
    c.def_prop_rw(
        "number_line_fit",
        nb::overload_cast<>(&RsmRationalPolynomial::number_line_fit,
                            nb::const_),
        [](RsmRationalPolynomial& self, const int& v) {
          self.number_line_fit(v);
        },
        doc("number_line_fit"));
    c.def_prop_rw(
        "number_sample_fit",
        nb::overload_cast<>(&RsmRationalPolynomial::number_sample_fit,
                            nb::const_),
        [](RsmRationalPolynomial& self, const int& v) {
          self.number_sample_fit(v);
        },
        doc("number_sample_fit"));
    c.def_prop_rw(
        "number_height_fit",
        nb::overload_cast<>(&RsmRationalPolynomial::number_height_fit,
                            nb::const_),
        [](RsmRationalPolynomial& self, const int& v) {
          self.number_height_fit(v);
        },
        doc("number_height_fit"));
    c.def_prop_rw(
        "number_second_pass_fit",
        nb::overload_cast<>(&RsmRationalPolynomial::number_second_pass_fit,
                            nb::const_),
        [](RsmRationalPolynomial& self, const int& v) {
          self.number_second_pass_fit(v);
        },
        doc("number_second_pass_fit"));
    c.def_prop_rw(
        "ignore_igc_error_in_fit",
        nb::overload_cast<>(&RsmRationalPolynomial::ignore_igc_error_in_fit,
                            nb::const_),
        [](RsmRationalPolynomial& self, const bool& v) {
          self.ignore_igc_error_in_fit(v);
        },
        doc("ignore_igc_error_in_fit"));
    c.def_prop_ro(
        "line_offset",
        nb::overload_cast<>(&RsmRationalPolynomial::line_offset, nb::const_),
        doc("line_offset"));
    c.def_prop_ro(
        "line_scale",
        nb::overload_cast<>(&RsmRationalPolynomial::line_scale, nb::const_),
        doc("line_scale"));
    c.def_prop_ro(
        "sample_offset",
        nb::overload_cast<>(&RsmRationalPolynomial::sample_offset, nb::const_),
        doc("sample_offset"));
    c.def_prop_ro(
        "sample_scale",
        nb::overload_cast<>(&RsmRationalPolynomial::sample_scale, nb::const_),
        doc("sample_scale"));
    c.def_prop_ro(
        "x_offset",
        nb::overload_cast<>(&RsmRationalPolynomial::x_offset, nb::const_),
        doc("x_offset"));
    c.def_prop_ro(
        "x_scale",
        nb::overload_cast<>(&RsmRationalPolynomial::x_scale, nb::const_),
        doc("x_scale"));
    c.def_prop_ro(
        "y_offset",
        nb::overload_cast<>(&RsmRationalPolynomial::y_offset, nb::const_),
        doc("y_offset"));
    c.def_prop_ro(
        "y_scale",
        nb::overload_cast<>(&RsmRationalPolynomial::y_scale, nb::const_),
        doc("y_scale"));
    c.def_prop_ro(
        "z_offset",
        nb::overload_cast<>(&RsmRationalPolynomial::z_offset, nb::const_),
        doc("z_offset"));
    c.def_prop_ro(
        "z_scale",
        nb::overload_cast<>(&RsmRationalPolynomial::z_scale, nb::const_),
        doc("z_scale"));
    c.def_prop_ro(
        "line_numerator",
        nb::overload_cast<>(&RsmRationalPolynomial::line_numerator, nb::const_),
        doc("line_numerator"));
    c.def_prop_ro("line_denominator",
                  nb::overload_cast<>(&RsmRationalPolynomial::line_denominator,
                                      nb::const_),
                  doc("line_denominator"));
    c.def_prop_ro("sample_numerator",
                  nb::overload_cast<>(&RsmRationalPolynomial::sample_numerator,
                                      nb::const_),
                  doc("sample_numerator"));
    c.def_prop_ro("sample_denominator",
                  nb::overload_cast<>(
                      &RsmRationalPolynomial::sample_denominator, nb::const_),
                  doc("sample_denominator"));
    c.def_prop_rw(
        "row_section_number",
        nb::overload_cast<>(&RsmRationalPolynomial::row_section_number,
                            nb::const_),
        [](RsmRationalPolynomial& self, const int& v) {
          self.row_section_number(v);
        },
        doc("row_section_number"));
    c.def_prop_rw(
        "col_section_number",
        nb::overload_cast<>(&RsmRationalPolynomial::col_section_number,
                            nb::const_),
        [](RsmRationalPolynomial& self, const int& v) {
          self.col_section_number(v);
        },
        doc("col_section_number"));
    c.def_prop_rw(
        "line_fit_error",
        nb::overload_cast<>(&RsmRationalPolynomial::line_fit_error, nb::const_),
        [](RsmRationalPolynomial& self, const std::optional<double>& v) {
          self.line_fit_error(v);
        },
        doc("line_fit_error"));
    c.def_prop_rw(
        "sample_fit_error",
        nb::overload_cast<>(&RsmRationalPolynomial::sample_fit_error,
                            nb::const_),
        [](RsmRationalPolynomial& self, const std::optional<double>& v) {
          self.sample_fit_error(v);
        },
        doc("sample_fit_error"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmRationalPolynomial>();
  }
}
