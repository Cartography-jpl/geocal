// Python bindings for rsm_grid.h, image_ground_connection.h, coordinate_converter.h (converted from rsm_grid.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm_grid.h"
#include "image_ground_connection.h"
#include "coordinate_converter.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rsm_grid(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RsmGrid");
    nb::class_<RsmGrid, RsmBase> c(m, "RsmGrid", doc());
    c.def(
        nb::new_([](int N_x, int N_y, int N_z, bool Ignore_igc_error_in_fit,
                    int Total_number_row_digit, int Total_number_col_digit,
                    int Number_fractional_row_digit,
                    int Number_fractional_col_digit, int Row_section_number,
                    int Col_section_number, const std::string& Image_identifier,
                    const std::string& Rsm_support_data_edition,
                    int Interpolation_order) {
          return std::make_shared<RsmGrid>(
              N_x, N_y, N_z, Ignore_igc_error_in_fit, Total_number_row_digit,
              Total_number_col_digit, Number_fractional_row_digit,
              Number_fractional_col_digit, Row_section_number,
              Col_section_number, Image_identifier, Rsm_support_data_edition,
              Interpolation_order);
        }),
        "N_x"_a, "N_y"_a, "N_z"_a, "Ignore_igc_error_in_fit"_a = false,
        "Total_number_row_digit"_a = 11, "Total_number_col_digit"_a = 11,
        "Number_fractional_row_digit"_a = 2,
        "Number_fractional_col_digit"_a = 2, "Row_section_number"_a = 1,
        "Col_section_number"_a = 1, "Image_identifier"_a = "",
        "Rsm_support_data_edition"_a = "fake-1", "Interpolation_order"_a = 3);
    c.def(
        "fit",
        [](RsmGrid& self, const std::shared_ptr<ImageGroundConnection>& Igc,
           const CoordinateConverter& Cconv, double Min_height,
           double Max_height, int Min_line, int Max_line, int Min_sample,
           int Max_sample, std::optional<double> Max_error) -> decltype(auto) {
          return self.fit(*Igc, Cconv, Min_height, Max_height, Min_line,
                          Max_line, Min_sample, Max_sample, Max_error);
        },
        "Igc"_a, "Cconv"_a, "Min_height"_a, "Max_height"_a, "Min_line"_a,
        "Max_line"_a, "Min_sample"_a, "Max_sample"_a, "Max_error"_a = 1.0,
        doc("fit"));
    c.def(
        "fit_corr",
        [](RsmGrid& self, const std::shared_ptr<ImageGroundConnection>& IGc,
           const CoordinateConverter& Cconv,
           const RsmBase& Rb) -> decltype(auto) {
          return self.fit_corr(*IGc, Cconv, Rb);
        },
        "IGc"_a, "Cconv"_a, "Rb"_a, doc("fit_corr"));
    c.def("image_coordinate",
          nb::overload_cast<double, double, double, bool>(
              &RsmGrid::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, "Extrapolate_ok"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<double, double, double>(&RsmGrid::image_coordinate,
                                                    nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<const blitz::Array<double, 1>&,
                            const blitz::Array<double, 1>&,
                            const blitz::Array<double, 1>&, bool>(
              &RsmGrid::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, "Extrapolate_ok"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<const blitz::Array<double, 1>&,
                            const blitz::Array<double, 1>&,
                            const blitz::Array<double, 1>&>(
              &RsmGrid::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<const blitz::Array<double, 2>&,
                            const blitz::Array<double, 2>&,
                            const blitz::Array<double, 2>&, bool>(
              &RsmGrid::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, "Extrapolate_ok"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<const blitz::Array<double, 2>&,
                            const blitz::Array<double, 2>&,
                            const blitz::Array<double, 2>&>(
              &RsmGrid::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<const blitz::Array<double, 3>&,
                            const blitz::Array<double, 3>&,
                            const blitz::Array<double, 3>&, bool>(
              &RsmGrid::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, "Extrapolate_ok"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<const blitz::Array<double, 3>&,
                            const blitz::Array<double, 3>&,
                            const blitz::Array<double, 3>&>(
              &RsmGrid::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("image_coordinate_jacobian",
          nb::overload_cast<double, double, double, bool>(
              &RsmGrid::image_coordinate_jacobian, nb::const_),
          "X"_a, "Y"_a, "Z"_a, "Extrapolate_ok"_a,
          doc("image_coordinate_jacobian"));
    c.def("image_coordinate_jacobian",
          nb::overload_cast<double, double, double>(
              &RsmGrid::image_coordinate_jacobian, nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate_jacobian"));
    c.def("number_x", nb::overload_cast<int>(&RsmGrid::number_x, nb::const_),
          "Zindex"_a, doc("number_x"));
    c.def("number_y", nb::overload_cast<int>(&RsmGrid::number_y, nb::const_),
          "Zindex"_a, doc("number_y"));
    c.def("x_offset", nb::overload_cast<int>(&RsmGrid::x_offset, nb::const_),
          "Zindex"_a, doc("x_offset"));
    c.def("y_offset", nb::overload_cast<int>(&RsmGrid::y_offset, nb::const_),
          "Zindex"_a, doc("y_offset"));
    c.def("extrapolate_x_direction", &RsmGrid::extrapolate_x_direction,
          doc("extrapolate_x_direction"));
    c.def("extrapolate_y_direction", &RsmGrid::extrapolate_y_direction,
          doc("extrapolate_y_direction"));
    c.def("extrapolate_z_direction", &RsmGrid::extrapolate_z_direction,
          doc("extrapolate_z_direction"));
    c.def_prop_ro("have_image_range", &RsmGrid::have_image_range,
                  doc("have_image_range"));
    c.def("image_range", &RsmGrid::image_range, "Min_line"_a, "Max_line"_a,
          "Min_sample"_a, "Max_sample"_a, doc("image_range"));
    c.def("tre_size", &RsmGrid::tre_size, doc("tre_size"));
    c.def("tre_string", &RsmGrid::tre_string, doc("tre_string"));
    c.def_static("read_tre_string", &RsmGrid::read_tre_string, "Tre_in"_a,
                 doc("read_tre_string"));
    c.def_prop_rw(
        "ignore_igc_error_in_fit",
        nb::overload_cast<>(&RsmGrid::ignore_igc_error_in_fit, nb::const_),
        [](RsmGrid& self, const bool& v) { self.ignore_igc_error_in_fit(v); },
        doc("ignore_igc_error_in_fit"));
    c.def_prop_ro("line_grid",
                  nb::overload_cast<>(&RsmGrid::line_grid, nb::const_),
                  doc("line_grid"));
    c.def_prop_ro("sample_grid",
                  nb::overload_cast<>(&RsmGrid::sample_grid, nb::const_),
                  doc("sample_grid"));
    c.def_prop_ro("number_z",
                  nb::overload_cast<>(&RsmGrid::number_z, nb::const_),
                  doc("number_z"));
    c.def_prop_ro("x_start", nb::overload_cast<>(&RsmGrid::x_start, nb::const_),
                  doc("x_start"));
    c.def_prop_ro("x_delta", nb::overload_cast<>(&RsmGrid::x_delta, nb::const_),
                  doc("x_delta"));
    c.def_prop_ro("y_start", nb::overload_cast<>(&RsmGrid::y_start, nb::const_),
                  doc("y_start"));
    c.def_prop_ro("y_delta", nb::overload_cast<>(&RsmGrid::y_delta, nb::const_),
                  doc("y_delta"));
    c.def_prop_ro("z_start", nb::overload_cast<>(&RsmGrid::z_start, nb::const_),
                  doc("z_start"));
    c.def_prop_ro("z_delta", nb::overload_cast<>(&RsmGrid::z_delta, nb::const_),
                  doc("z_delta"));
    c.def_prop_rw(
        "interpolation_order",
        nb::overload_cast<>(&RsmGrid::interpolation_order, nb::const_),
        [](RsmGrid& self, int v) { self.interpolation_order(v); },
        doc("interpolation_order"));
    c.def_prop_rw(
        "total_number_row_digit",
        nb::overload_cast<>(&RsmGrid::total_number_row_digit, nb::const_),
        [](RsmGrid& self, const int& v) { self.total_number_row_digit(v); },
        doc("total_number_row_digit"));
    c.def_prop_rw(
        "total_number_col_digit",
        nb::overload_cast<>(&RsmGrid::total_number_col_digit, nb::const_),
        [](RsmGrid& self, const int& v) { self.total_number_col_digit(v); },
        doc("total_number_col_digit"));
    c.def_prop_rw(
        "number_fractional_row_digit",
        nb::overload_cast<>(&RsmGrid::number_fractional_row_digit, nb::const_),
        [](RsmGrid& self, const int& v) {
          self.number_fractional_row_digit(v);
        },
        doc("number_fractional_row_digit"));
    c.def_prop_rw(
        "number_fractional_col_digit",
        nb::overload_cast<>(&RsmGrid::number_fractional_col_digit, nb::const_),
        [](RsmGrid& self, const int& v) {
          self.number_fractional_col_digit(v);
        },
        doc("number_fractional_col_digit"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmGrid>();
  }
}
