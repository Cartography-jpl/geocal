// Python bindings for rsm_multi_section.h, image_ground_connection.h, coordinate_converter.h (converted from rsm_multi_section.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm_multi_section.h"
#include "image_ground_connection.h"
#include "coordinate_converter.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rsm_multi_section(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RsmMultiSection");
    nb::class_<RsmMultiSection, RsmBase> c(m, "RsmMultiSection", doc());
    c.def(nb::new_([](int Nline, int Nsamp, int Nrow_section, int Ncol_section,
                      const RsmBase& Rsm_prototype, int Border) {
            return std::make_shared<RsmMultiSection>(Nline, Nsamp, Nrow_section,
                                                     Ncol_section,
                                                     Rsm_prototype, Border);
          }),
          "Nline"_a, "Nsamp"_a, "Nrow_section"_a, "Ncol_section"_a,
          "Rsm_prototype"_a, "Border"_a = 5);
    c.def(
        "fit",
        [](RsmMultiSection& self,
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
    c.def(
        "fit_start",
        [](RsmMultiSection& self,
           const std::shared_ptr<ImageGroundConnection>& Igc,
           const CoordinateConverter& Cconv, double Min_height,
           double Max_height) -> decltype(auto) {
          return self.fit_start(*Igc, Cconv, Min_height, Max_height);
        },
        "Igc"_a, "Cconv"_a, "Min_height"_a, "Max_height"_a, doc("fit_start"));
    c.def("fit_start",
          nb::overload_cast<const blitz::Array<double, 2>&>(
              &RsmMultiSection::fit_start),
          "Data"_a, doc("fit_start"));
    c.def(
        "fit_section",
        [](RsmMultiSection& self, int i, int j,
           const std::shared_ptr<ImageGroundConnection>& Igc,
           const CoordinateConverter& Cconv, double Min_height,
           double Max_height,
           std::optional<double> Max_error) -> decltype(auto) {
          return self.fit_section(i, j, *Igc, Cconv, Min_height, Max_height,
                                  Max_error);
        },
        "i"_a, "j"_a, "Igc"_a, "Cconv"_a, "Min_height"_a, "Max_height"_a,
        "Max_error"_a = 1.0, doc("fit_section"));
    c.def("fit_section",
          nb::overload_cast<int, int, const blitz::Array<double, 2>&>(
              &RsmMultiSection::fit_section),
          "i"_a, "j"_a, "Data"_a, doc("fit_section"));
    c.def("section",
          nb::overload_cast<int, int>(&RsmMultiSection::section, nb::const_),
          "i"_a, "j"_a, doc("section"));
    c.def("section",
          nb::overload_cast<int, int, const std::shared_ptr<RsmBase>&>(
              &RsmMultiSection::section),
          "i"_a, "j"_a, "V"_a, doc("section"));
    c.def("section_ls",
          nb::overload_cast<double, double>(&RsmMultiSection::section_ls,
                                            nb::const_),
          "Line"_a, "Sample"_a, doc("section_ls"));
    c.def("section_xyz",
          nb::overload_cast<double, double, double>(
              &RsmMultiSection::section_xyz, nb::const_),
          "X"_a, "Y"_a, "Z"_a, doc("section_xyz"));
    c.def("tre_string", &RsmMultiSection::tre_string, doc("tre_string"));
    c.def_static("read_tre_string", &RsmMultiSection::read_tre_string,
                 "Tre_in"_a, doc("read_tre_string"));
    c.def_prop_ro(
        "number_row_section",
        nb::overload_cast<>(&RsmMultiSection::number_row_section, nb::const_),
        doc("number_row_section"));
    c.def_prop_ro(
        "number_col_section",
        nb::overload_cast<>(&RsmMultiSection::number_col_section, nb::const_),
        doc("number_col_section"));
    c.def_prop_ro("number_line", &RsmMultiSection::number_line,
                  doc("number_line"));
    c.def_prop_ro("number_sample", &RsmMultiSection::number_sample,
                  doc("number_sample"));
    c.def_prop_ro("number_line_per_section",
                  nb::overload_cast<>(&RsmMultiSection::number_line_per_section,
                                      nb::const_),
                  doc("number_line_per_section"));
    c.def_prop_ro("number_sample_per_section",
                  nb::overload_cast<>(
                      &RsmMultiSection::number_sample_per_section, nb::const_),
                  doc("number_sample_per_section"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmMultiSection>();
  }
}
