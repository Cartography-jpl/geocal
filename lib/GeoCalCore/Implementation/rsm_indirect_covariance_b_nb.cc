// Python bindings for rsm_indirect_covariance_b.h, rsm_id.h, coordinate_converter.h, image_ground_connection.h (converted from rsm_indirect_covariance_b.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm_indirect_covariance_b.h"
#include "rsm_id.h"
#include "coordinate_converter.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rsm_indirect_covariance_b(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RsmBSubgroup");
    nb::class_<RsmBSubgroup> c(m, "RsmBSubgroup", doc(), nb::dynamic_attr(),
                               nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<RsmBSubgroup>(); }));
    c.def(nb::new_([](const blitz::Array<double, 2>& Cov,
                      int Time_correlation_domain_flag,
                      const blitz::Array<double, 2>& Time_correlation) {
            return std::make_shared<RsmBSubgroup>(
                Cov, Time_correlation_domain_flag, Time_correlation);
          }),
          "Cov"_a, "Time_correlation_domain_flag"_a, "Time_correlation"_a);
    c.def(nb::new_([](const blitz::Array<double, 2>& Cov,
                      int Time_correlation_domain_flag, double A, double alpha,
                      double beta, double T) {
            return std::make_shared<RsmBSubgroup>(
                Cov, Time_correlation_domain_flag, A, alpha, beta, T);
          }),
          "Cov"_a, "Time_correlation_domain_flag"_a, "A"_a, "alpha"_a, "beta"_a,
          "T"_a);
    c.def_prop_ro(
        "number_parameter",
        nb::overload_cast<>(&RsmBSubgroup::number_parameter, nb::const_),
        doc("number_parameter"));
    c.def_prop_ro(
        "is_csm_correlation",
        nb::overload_cast<>(&RsmBSubgroup::is_csm_correlation, nb::const_),
        doc("is_csm_correlation"));
    c.def_prop_ro("covariance",
                  nb::overload_cast<>(&RsmBSubgroup::covariance, nb::const_),
                  doc("covariance"));
    c.def_prop_ro(
        "time_correlation",
        nb::overload_cast<>(&RsmBSubgroup::time_correlation, nb::const_),
        doc("time_correlation"));
    c.def_prop_ro("time_correlation_domain_flag",
                  nb::overload_cast<>(
                      &RsmBSubgroup::time_correlation_domain_flag, nb::const_),
                  doc("time_correlation_domain_flag"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmBSubgroup>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::RsmBUnmodeledCovariance");
    nb::class_<RsmBUnmodeledCovariance> c(m, "RsmBUnmodeledCovariance", doc(),
                                          nb::dynamic_attr(),
                                          nb::is_weak_referenceable());
    c.def(
        nb::new_([]() { return std::make_shared<RsmBUnmodeledCovariance>(); }));
    c.def(nb::new_([](const blitz::Array<double, 2>& Cov,
                      const blitz::Array<double, 2>& Row_time_correlation,
                      const blitz::Array<double, 2>& Col_time_correlation) {
            return std::make_shared<RsmBUnmodeledCovariance>(
                Cov, Row_time_correlation, Col_time_correlation);
          }),
          "Cov"_a, "Row_time_correlation"_a, "Col_time_correlation"_a);
    c.def(nb::new_([](const blitz::Array<double, 2>& Cov, double Row_A,
                      double Row_alpha, double Row_beta, double Row_T,
                      double Col_A, double Col_alpha, double Col_beta,
                      double Col_T) {
            return std::make_shared<RsmBUnmodeledCovariance>(
                Cov, Row_A, Row_alpha, Row_beta, Row_T, Col_A, Col_alpha,
                Col_beta, Col_T);
          }),
          "Cov"_a, "Row_A"_a, "Row_alpha"_a, "Row_beta"_a, "Row_T"_a, "Col_A"_a,
          "Col_alpha"_a, "Col_beta"_a, "Col_T"_a);
    c.def_prop_ro("is_csm_correlation",
                  nb::overload_cast<>(
                      &RsmBUnmodeledCovariance::is_csm_correlation, nb::const_),
                  doc("is_csm_correlation"));
    c.def_prop_ro(
        "covariance",
        nb::overload_cast<>(&RsmBUnmodeledCovariance::covariance, nb::const_),
        doc("covariance"));
    c.def_prop_ro(
        "row_time_correlation",
        nb::overload_cast<>(&RsmBUnmodeledCovariance::row_time_correlation,
                            nb::const_),
        doc("row_time_correlation"));
    c.def_prop_ro(
        "col_time_correlation",
        nb::overload_cast<>(&RsmBUnmodeledCovariance::col_time_correlation,
                            nb::const_),
        doc("col_time_correlation"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmBUnmodeledCovariance>();
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): RsmBParameterDesc; their methods are bound here.
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::RsmIndirectCovarianceB");
    nb::class_<RsmIndirectCovarianceB, RsmIndirectCovariance> c(
        m, "RsmIndirectCovarianceB", doc());
    cxx_python_rules_nb::cxx_bases(c, {"RsmBParameterDesc"});
    c.def(nb::new_([](const std::string& Image_identifier,
                      const std::string& Rsm_support_data_edition,
                      const std::string& Triangulation_id) {
            return std::make_shared<RsmIndirectCovarianceB>(
                Image_identifier, Rsm_support_data_edition, Triangulation_id);
          }),
          "Image_identifier"_a = "", "Rsm_support_data_edition"_a = "fake-1",
          "Triangulation_id"_a = "");
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc,
                      double H_min, double H_max, const RsmId& Rsm_id,
                      const std::string& Triangulation_id) {
            return std::make_shared<RsmIndirectCovarianceB>(
                *Igc, H_min, H_max, Rsm_id, Triangulation_id);
          }),
          "Igc"_a, "H_min"_a, "H_max"_a, "Rsm_id"_a, "Triangulation_id"_a = "");
    c.def("tre_string", &RsmIndirectCovarianceB::tre_string, doc("tre_string"));
    c.def_static("read_tre_string", &RsmIndirectCovarianceB::read_tre_string,
                 "Tre_in"_a, doc("read_tre_string"));
    c.def("subgroup_i", &RsmIndirectCovarianceB::subgroup_i, "I"_a,
          doc("subgroup_i"));
    c.def("add_subgroup", &RsmIndirectCovarianceB::add_subgroup, "V"_a,
          doc("add_subgroup"));
    c.def("check_consistent", &RsmIndirectCovarianceB::check_consistent,
          doc("check_consistent"));
    c.def("add_identity_gradient",
          &RsmIndirectCovarianceB::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_rw(
        "covariance_version_date",
        nb::overload_cast<>(&RsmIndirectCovarianceB::covariance_version_date,
                            nb::const_),
        [](RsmIndirectCovarianceB& self, const std::string& v) {
          self.covariance_version_date(v);
        },
        doc("covariance_version_date"));
    c.def_prop_ro(
        "has_indirect_error_covariance",
        nb::overload_cast<>(
            &RsmIndirectCovarianceB::has_indirect_error_covariance, nb::const_),
        doc("has_indirect_error_covariance"));
    c.def_prop_ro("has_unmodeled_error_covariance",
                  nb::overload_cast<>(
                      &RsmIndirectCovarianceB::has_unmodeled_error_covariance,
                      nb::const_),
                  doc("has_unmodeled_error_covariance"));
    c.def_prop_ro(
        "number_original_parameter",
        nb::overload_cast<>(&RsmIndirectCovarianceB::number_original_parameter,
                            nb::const_),
        doc("number_original_parameter"));
    c.def_prop_rw(
        "subgroup",
        nb::overload_cast<>(&RsmIndirectCovarianceB::subgroup, nb::const_),
        [](RsmIndirectCovarianceB& self,
           const std::vector<std::shared_ptr<RsmBSubgroup>>& v) {
          self.subgroup(v);
        },
        doc("subgroup"));
    c.def_prop_rw(
        "mapping_matrix",
        nb::overload_cast<>(&RsmIndirectCovarianceB::mapping_matrix,
                            nb::const_),
        [](RsmIndirectCovarianceB& self, const blitz::Array<double, 2>& v) {
          self.mapping_matrix(v);
        },
        doc("mapping_matrix"));
    c.def_prop_rw(
        "unmodeled_covariance",
        nb::overload_cast<>(&RsmIndirectCovarianceB::unmodeled_covariance,
                            nb::const_),
        [](RsmIndirectCovarianceB& self,
           const std::shared_ptr<RsmBUnmodeledCovariance>& v) {
          self.unmodeled_covariance(v);
        },
        doc("unmodeled_covariance"));
    c.def_prop_ro("number_parameter",
                  nb::overload_cast<>(&RsmIndirectCovarianceB::number_parameter,
                                      nb::const_),
                  doc("number_parameter"));
    c.def_prop_rw(
        "coordinate_converter",
        nb::overload_cast<>(&RsmIndirectCovarianceB::coordinate_converter,
                            nb::const_),
        [](RsmIndirectCovarianceB& self,
           const std::shared_ptr<LocalRcConverter>& v) {
          self.coordinate_converter(v);
        },
        doc("coordinate_converter"));
    c.def_prop_ro("normalization_scale",
                  nb::overload_cast<>(
                      &RsmIndirectCovarianceB::normalization_scale, nb::const_),
                  doc("normalization_scale"));
    c.def_prop_ro(
        "normalization_offset",
        nb::overload_cast<>(&RsmIndirectCovarianceB::normalization_offset,
                            nb::const_),
        doc("normalization_offset"));
    c.def_prop_ro(
        "using_basis",
        nb::overload_cast<>(&RsmIndirectCovarianceB::using_basis, nb::const_),
        doc("using_basis"));
    c.def_prop_rw(
        "row_power",
        nb::overload_cast<>(&RsmIndirectCovarianceB::row_power, nb::const_),
        [](RsmIndirectCovarianceB& self, const blitz::Array<int, 2>& v) {
          self.row_power(v);
        },
        doc("row_power"));
    c.def_prop_rw(
        "col_power",
        nb::overload_cast<>(&RsmIndirectCovarianceB::col_power, nb::const_),
        [](RsmIndirectCovarianceB& self, const blitz::Array<int, 2>& v) {
          self.col_power(v);
        },
        doc("col_power"));
    c.def("_v_parameter",
          nb::overload_cast<>(&RsmIndirectCovarianceB::parameter, nb::const_));
    c.def(
        "_v_parameter",
        [](RsmIndirectCovarianceB& self, const blitz::Array<double, 1>& v) {
          self.parameter(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          nb::overload_cast<>(
              &RsmIndirectCovarianceB::parameter_with_derivative, nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](RsmIndirectCovarianceB& self, const ArrayAd<double, 1>& v) {
          self.parameter_with_derivative(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_with_derivative",
        [](nb::handle self) {
          return self.attr("_v_parameter_with_derivative")();
        },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_with_derivative")(v);
        },
        doc("parameter_with_derivative"));
    c.def_prop_ro("parameter_name",
                  nb::overload_cast<>(&RsmIndirectCovarianceB::parameter_name,
                                      nb::const_),
                  doc("parameter_name"));
    c.def("_v_parameter_subset",
          nb::overload_cast<>(&RsmIndirectCovarianceB::parameter_subset,
                              nb::const_));
    c.def(
        "_v_parameter_subset",
        [](RsmIndirectCovarianceB& self, const blitz::Array<double, 1>& v) {
          self.parameter_subset(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_subset",
        [](nb::handle self) { return self.attr("_v_parameter_subset")(); },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_subset")(v);
        },
        doc("parameter_subset"));
    c.def("_v_parameter_with_derivative_subset",
          nb::overload_cast<>(
              &RsmIndirectCovarianceB::parameter_with_derivative_subset,
              nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](RsmIndirectCovarianceB& self, const ArrayAd<double, 1>& v) {
          self.parameter_with_derivative_subset(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_with_derivative_subset",
        [](nb::handle self) {
          return self.attr("_v_parameter_with_derivative_subset")();
        },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_with_derivative_subset")(v);
        },
        doc("parameter_with_derivative_subset"));
    c.def_prop_ro(
        "parameter_name_subset",
        nb::overload_cast<>(&RsmIndirectCovarianceB::parameter_name_subset,
                            nb::const_),
        doc("parameter_name_subset"));
    c.def_prop_ro("parameter_mask",
                  nb::overload_cast<>(&RsmIndirectCovarianceB::parameter_mask,
                                      nb::const_),
                  doc("parameter_mask"));
    // Two Printable bases (RsmIndirectCovariance's and RsmBParameterDesc's).
    cxx_python_rules_nb::printable_via<RsmIndirectCovariance>(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmIndirectCovarianceB>();
  }
  cxx_python_rules_nb::unhashable(
      nb::bind_vector<std::vector<std::shared_ptr<RsmBSubgroup>>>(
          m, "Vector_RsmBSubgroup", nb::dynamic_attr(),
          nb::is_weak_referenceable()));
}
