// Python bindings for rsm_base.h, image_ground_connection.h, coordinate_converter.h (converted from rsm_base.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm_base.h"
#include "image_ground_connection.h"
#include "coordinate_converter.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rsm_base(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RsmBase");
    nb::class_<RsmBase> c(m, "RsmBase", doc(), nb::dynamic_attr(),
                          nb::is_weak_referenceable());
    c.def("clone", &RsmBase::clone, doc("clone"));
    c.def("image_coordinate",
          nb::overload_cast<double, double, double>(&RsmBase::image_coordinate,
                                                    nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<const blitz::Array<double, 1>&,
                            const blitz::Array<double, 1>&,
                            const blitz::Array<double, 1>&>(
              &RsmBase::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<const blitz::Array<double, 2>&,
                            const blitz::Array<double, 2>&,
                            const blitz::Array<double, 2>&>(
              &RsmBase::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<const blitz::Array<double, 3>&,
                            const blitz::Array<double, 3>&,
                            const blitz::Array<double, 3>&>(
              &RsmBase::image_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("image_coordinate_jacobian", &RsmBase::image_coordinate_jacobian,
          "X"_a, "Y"_a, "Z"_a, doc("image_coordinate_jacobian"));
    // Returns (X_guess, Y_guess) (the output arguments were lost, finding
    // 114)
    c.def(
        "initial_guess",
        [](const RsmBase& self, double Line, double Sample, double Z) {
          double x{};
          double y{};
          self.initial_guess(Line, Sample, Z, x, y);
          return nb::make_tuple(x, y);
        },
        "Line"_a, "Sample"_a, "Z"_a, doc("initial_guess"));
    c.def("initial_guess_z", &RsmBase::initial_guess_z, "Line"_a, "Sample"_a,
          doc("initial_guess_z"));
    c.def(
        "fit",
        [](RsmBase& self, const std::shared_ptr<ImageGroundConnection>& Igc,
           const CoordinateConverter& Cconv, double Min_height,
           double Max_height, int Min_line, int Max_line, int Min_sample,
           int Max_sample, std::optional<double> Max_error) -> decltype(auto) {
          return self.fit(*Igc, Cconv, Min_height, Max_height, Min_line,
                          Max_line, Min_sample, Max_sample, Max_error);
        },
        "Igc"_a, "Cconv"_a, "Min_height"_a, "Max_height"_a, "Min_line"_a,
        "Max_line"_a, "Min_sample"_a, "Max_sample"_a, "Max_error"_a = 1.0,
        doc("fit"));
    c.def("fit_data", &RsmBase::fit_data, "Data"_a, "Min_line"_a, "Max_line"_a,
          "Min_sample"_a, "Max_sample"_a, doc("fit_data"));
    c.def_static(
        "generate_data",
        [](const std::shared_ptr<ImageGroundConnection>& Igc,
           const CoordinateConverter& Cconv, double Min_x, double Max_x,
           double Min_y, double Max_y, double Min_z, double Max_z, int Numx,
           int Numy, int Numz) -> decltype(auto) {
          return RsmBase::generate_data(*Igc, Cconv, Min_x, Max_x, Min_y, Max_y,
                                        Min_z, Max_z, Numx, Numy, Numz);
        },
        "Igc"_a, "Cconv"_a, "Min_x"_a, "Max_x"_a, "Min_y"_a, "Max_y"_a,
        "Min_z"_a, "Max_z"_a, "Numx"_a, "Numy"_a, "Numz"_a,
        doc("generate_data"));
    c.def("set_z_range", &RsmBase::set_z_range, "Z_min"_a, "Z_max"_a,
          doc("set_z_range"));
    c.def("check_zero_crossing", &RsmBase::check_zero_crossing,
          "Grid_spacing"_a = 0.01, doc("check_zero_crossing"));
    c.def_prop_ro("min_line",
                  nb::overload_cast<>(&RsmBase::min_line, nb::const_),
                  doc("min_line"));
    c.def_prop_ro("max_line",
                  nb::overload_cast<>(&RsmBase::max_line, nb::const_),
                  doc("max_line"));
    c.def_prop_ro("min_sample",
                  nb::overload_cast<>(&RsmBase::min_sample, nb::const_),
                  doc("min_sample"));
    c.def_prop_ro("max_sample",
                  nb::overload_cast<>(&RsmBase::max_sample, nb::const_),
                  doc("max_sample"));
    c.def_prop_ro("min_x", nb::overload_cast<>(&RsmBase::min_x, nb::const_),
                  doc("min_x"));
    c.def_prop_ro("max_x", nb::overload_cast<>(&RsmBase::max_x, nb::const_),
                  doc("max_x"));
    c.def_prop_ro("min_y", nb::overload_cast<>(&RsmBase::min_y, nb::const_),
                  doc("min_y"));
    c.def_prop_ro("max_y", nb::overload_cast<>(&RsmBase::max_y, nb::const_),
                  doc("max_y"));
    c.def_prop_ro("min_z", nb::overload_cast<>(&RsmBase::min_z, nb::const_),
                  doc("min_z"));
    c.def_prop_ro("max_z", nb::overload_cast<>(&RsmBase::max_z, nb::const_),
                  doc("max_z"));
    c.def_prop_rw(
        "image_identifier",
        nb::overload_cast<>(&RsmBase::image_identifier, nb::const_),
        [](RsmBase& self, const std::string& v) { self.image_identifier(v); },
        doc("image_identifier"));
    c.def_prop_rw(
        "rsm_support_data_edition",
        nb::overload_cast<>(&RsmBase::rsm_support_data_edition, nb::const_),
        [](RsmBase& self, const std::string& v) {
          self.rsm_support_data_edition(v);
        },
        doc("rsm_support_data_edition"));
    c.def_prop_rw(
        "row_section_number",
        nb::overload_cast<>(&RsmBase::row_section_number, nb::const_),
        [](RsmBase& self, const int& v) { self.row_section_number(v); },
        doc("row_section_number"));
    c.def_prop_rw(
        "col_section_number",
        nb::overload_cast<>(&RsmBase::col_section_number, nb::const_),
        [](RsmBase& self, const int& v) { self.col_section_number(v); },
        doc("col_section_number"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmBase>();
  }
}
