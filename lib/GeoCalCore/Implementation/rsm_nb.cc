// Python bindings for rsm.h, image_ground_connection.h (converted from rsm.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rsm(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Rsm");
    nb::class_<Rsm, WithParameterNested> c(m, "Rsm", doc());
    c.def(nb::new_([](const std::shared_ptr<RsmId>& Rsm_id) {
            return std::make_shared<Rsm>(Rsm_id);
          }),
          "Rsm_id"_a);
    c.def(nb::new_([](const std::shared_ptr<RsmBase>& Rp,
                      const std::shared_ptr<CoordinateConverter>& Cconv) {
            return std::make_shared<Rsm>(Rp, Cconv);
          }),
          "Rp"_a, "Cconv"_a);
    c.def("ground_coordinate", &Rsm::ground_coordinate, "Ic"_a, "D"_a,
          doc("ground_coordinate"));
    c.def("ground_intersection", &Rsm::ground_intersection, "Ic"_a, "D"_a,
          "Z_accuracy"_a = 1e-2, doc("ground_intersection"));
    c.def("polish_intersection", &Rsm::polish_intersection, "Ic"_a, "D"_a,
          "Surfp"_a, "Z_accuracy"_a = 1e-2, doc("polish_intersection"));
    c.def("ground_coordinate_z", &Rsm::ground_coordinate_z, "Ic"_a, "Z"_a,
          doc("ground_coordinate_z"));
    c.def("ground_coordinate_approx_height",
          &Rsm::ground_coordinate_approx_height, "Ic"_a, "H"_a,
          doc("ground_coordinate_approx_height"));
    c.def(
        "image_coordinate",
        [](const Rsm& self, const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate"));
    c.def(
        "image_coordinate",
        [](const Rsm& self, double X, double Y, double Z) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate(X, Y, Z, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "X"_a, "Y"_a, "Z"_a, doc("image_coordinate"));
    c.def("image_coordinate_jacobian", &Rsm::image_coordinate_jacobian, "X"_a,
          "Y"_a, "Z"_a, doc("image_coordinate_jacobian"));
    c.def("image_coordinate_jac_parm", &Rsm::image_coordinate_jac_parm, "Gc"_a,
          doc("image_coordinate_jac_parm"));
    c.def(
        "fit",
        [](Rsm& self, const std::shared_ptr<ImageGroundConnection>& Igc,
           double Min_height, double Max_height,
           std::optional<double> Max_error) -> decltype(auto) {
          return self.fit(*Igc, Min_height, Max_height, Max_error);
        },
        "Igc"_a, "Min_height"_a, "Max_height"_a, "Max_error"_a = 1.0,
        doc("fit"));
    c.def("fit_data", &Rsm::fit_data, "Data"_a, "Nline"_a, "Nsamp"_a,
          doc("fit_data"));
    c.def(
        "fill_in_ground_domain_vertex",
        [](Rsm& self, const std::shared_ptr<ImageGroundConnection>& Igc,
           double Min_height, double Max_height) -> decltype(auto) {
          return self.fill_in_ground_domain_vertex(*Igc, Min_height,
                                                   Max_height);
        },
        "Igc"_a, "Min_height"_a, "Max_height"_a,
        doc("fill_in_ground_domain_vertex"));
    c.def("fill_in_ground_domain_vertex",
          nb::overload_cast<>(&Rsm::fill_in_ground_domain_vertex),
          doc("fill_in_ground_domain_vertex"));
    c.def("compare_data", &Rsm::compare_data, "Data"_a, doc("compare_data"));
    c.def("compare_data_dist", &Rsm::compare_data_dist, "Data"_a,
          doc("compare_data_dist"));
    c.def(
        "compare_igc",
        [](const Rsm& self, const std::shared_ptr<ImageGroundConnection>& Igc,
           int Number_line_spacing, int Number_sample_spacing, double Height) {
          blitz::Array<double, 2> out0{};
          blitz::Array<double, 2> out1{};
          blitz::Array<double, 2> out2{};
          blitz::Array<double, 2> out3{};
          blitz::Array<double, 2> out4{};
          self.compare_igc(*Igc, Number_line_spacing, Number_sample_spacing,
                           Height, out0, out1, out2, out3, out4);
          return nb::make_tuple(out0, out1, out2, out3, out4);
        },
        "Igc"_a, "Number_line_spacing"_a, "Number_sample_spacing"_a, "Height"_a,
        doc("compare_igc"));
    c.def(
        "mapping_matrix",
        [](Rsm& self, const std::shared_ptr<ImageGroundConnection>& Igc,
           double Min_height, double Max_height, int Nline_fit, int Nsample_fit,
           int Nheight_fit, bool Ignore_igc_error_in_fit) -> decltype(auto) {
          return self.mapping_matrix(*Igc, Min_height, Max_height, Nline_fit,
                                     Nsample_fit, Nheight_fit,
                                     Ignore_igc_error_in_fit);
        },
        "Igc"_a, "Min_height"_a, "Max_height"_a, "Nline_fit"_a = 20,
        "Nsample_fit"_a = 20, "Nheight_fit"_a = 20,
        "Ignore_igc_error_in_fit"_a = false, doc("mapping_matrix"));
    c.def("check_zero_crossing", &Rsm::check_zero_crossing,
          "Grid_spacing"_a = 0.01, doc("check_zero_crossing"));
    c.def(
        "generate_data",
        [](const Rsm& self, const std::shared_ptr<ImageGroundConnection>& Igc,
           double Min_height, double Max_height, int Nline_fit, int Nsample_fit,
           int Nheight_fit, int Nsecond_pass_fit, int Min_line, int Max_line,
           int Min_sample, int Max_sample,
           bool Ignore_igc_error) -> decltype(auto) {
          return self.generate_data(*Igc, Min_height, Max_height, Nline_fit,
                                    Nsample_fit, Nheight_fit, Nsecond_pass_fit,
                                    Min_line, Max_line, Min_sample, Max_sample,
                                    Ignore_igc_error);
        },
        "Igc"_a, "Min_height"_a, "Max_height"_a, "Nline_fit"_a = 20,
        "Nsample_fit"_a = 20, "Nheight_fit"_a = 5, "Nsecond_pass_fit"_a = 20,
        "Min_line"_a = 0, "Max_line"_a = -1, "Min_sample"_a = 0,
        "Max_sample"_a = -1, "Ignore_igc_error"_a = true, doc("generate_data"));
    c.def_prop_ro("rsm_id", nb::overload_cast<>(&Rsm::rsm_id, nb::const_),
                  doc("rsm_id"));
    c.def_prop_rw(
        "rsm_direct_covariance",
        nb::overload_cast<>(&Rsm::rsm_direct_covariance, nb::const_),
        [](Rsm& self, const std::shared_ptr<RsmDirectCovariance>& v) {
          self.rsm_direct_covariance(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("rsm_direct_covariance"));
    c.def_prop_rw(
        "rsm_indirect_covariance",
        nb::overload_cast<>(&Rsm::rsm_indirect_covariance, nb::const_),
        [](Rsm& self, const std::shared_ptr<RsmIndirectCovariance>& v) {
          self.rsm_indirect_covariance(v);
        },
        nb::for_setter(nb::arg("value").none()),
        doc("rsm_indirect_covariance"));
    c.def_prop_rw(
        "rsm_adjustable_parameter",
        nb::overload_cast<>(&Rsm::rsm_adjustable_parameter, nb::const_),
        [](Rsm& self, const std::shared_ptr<RsmAdjustableParameter>& v) {
          self.rsm_adjustable_parameter(v);
        },
        nb::for_setter(nb::arg("value").none()),
        doc("rsm_adjustable_parameter"));
    c.def_prop_rw(
        "rsm_base", nb::overload_cast<>(&Rsm::rsm_base, nb::const_),
        [](Rsm& self, const std::shared_ptr<RsmBase>& v) { self.rsm_base(v); },
        doc("rsm_base"));
    c.def_prop_rw(
        "coordinate_converter",
        nb::overload_cast<>(&Rsm::coordinate_converter, nb::const_),
        [](Rsm& self, const std::shared_ptr<CoordinateConverter>& v) {
          self.coordinate_converter(v);
        },
        doc("coordinate_converter"));
    c.def_prop_rw(
        "image_identifier",
        nb::overload_cast<>(&Rsm::image_identifier, nb::const_),
        [](Rsm& self, const std::string& v) { self.image_identifier(v); },
        doc("image_identifier"));
    c.def_prop_rw(
        "rsm_support_data_edition",
        nb::overload_cast<>(&Rsm::rsm_support_data_edition, nb::const_),
        [](Rsm& self, const std::string& v) {
          self.rsm_support_data_edition(v);
        },
        doc("rsm_support_data_edition"));
    c.def_prop_rw(
        "naif_code", nb::overload_cast<>(&Rsm::naif_code, nb::const_),
        [](Rsm& self, const int& v) { self.naif_code(v); }, doc("naif_code"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Rsm>();
  }
}
