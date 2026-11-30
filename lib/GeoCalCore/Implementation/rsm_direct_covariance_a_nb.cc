// Python bindings for rsm_direct_covariance_a.h, rsm_id.h, coordinate_converter.h, image_ground_connection.h (converted from rsm_direct_covariance_a.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm_direct_covariance_a.h"
#include "rsm_id.h"
#include "coordinate_converter.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rsm_direct_covariance_a(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RsmDirectCovarianceA");
    nb::class_<RsmDirectCovarianceA, RsmDirectCovariance> c(
        m, "RsmDirectCovarianceA", doc());
    c.def(nb::new_([](const std::string& Image_identifier,
                      const std::string& Rsm_support_data_edition,
                      const std::string& Triangulation_id) {
            return std::make_shared<RsmDirectCovarianceA>(
                Image_identifier, Rsm_support_data_edition, Triangulation_id);
          }),
          "Image_identifier"_a = "", "Rsm_support_data_edition"_a = "fake-1",
          "Triangulation_id"_a = "");
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc,
                      const RsmId& Rsm_id, const std::string& Triangulation_id,
                      bool Activate_image_correction,
                      bool Activate_ground_rotation,
                      bool Activate_ground_correction) {
            return std::make_shared<RsmDirectCovarianceA>(
                *Igc, Rsm_id, Triangulation_id, Activate_image_correction,
                Activate_ground_rotation, Activate_ground_correction);
          }),
          "Igc"_a, "Rsm_id"_a, "Triangulation_id"_a = "",
          "Activate_image_correction"_a = false,
          "Activate_ground_rotation"_a = false,
          "Activate_ground_correction"_a = false);
    c.def("tre_string", &RsmDirectCovarianceA::tre_string, doc("tre_string"));
    c.def_static("read_tre_string", &RsmDirectCovarianceA::read_tre_string,
                 "Tre_in"_a, doc("read_tre_string"));
    c.def("activate_image_correction",
          &RsmDirectCovarianceA::activate_image_correction,
          doc("activate_image_correction"));
    c.def("activate_ground_rotation",
          &RsmDirectCovarianceA::activate_ground_rotation,
          doc("activate_ground_rotation"));
    c.def("activate_ground_correction",
          &RsmDirectCovarianceA::activate_ground_correction,
          doc("activate_ground_correction"));
    c.def_prop_rw(
        "covariance",
        nb::overload_cast<>(&RsmDirectCovarianceA::covariance, nb::const_),
        [](RsmDirectCovarianceA& self, const blitz::Array<double, 2>& v) {
          self.covariance(v);
        },
        doc("covariance"));
    c.def("add_image", &RsmDirectCovarianceA::add_image, "Image_identifier"_a,
          "Number_parm"_a, doc("add_image"));
    c.def_prop_ro("number_image", &RsmDirectCovarianceA::number_image,
                  doc("number_image"));
    c.def("image_identifier_i", &RsmDirectCovarianceA::image_identifier_i,
          "ind"_a, doc("image_identifier_i"));
    c.def("number_parameter_i", &RsmDirectCovarianceA::number_parameter_i,
          "ind"_a, doc("number_parameter_i"));
    c.def_prop_ro(
        "parameter_name",
        nb::overload_cast<>(&RsmDirectCovarianceA::parameter_name, nb::const_),
        doc("parameter_name"));
    c.def_prop_rw(
        "coordinate_converter",
        nb::overload_cast<>(&RsmDirectCovarianceA::coordinate_converter,
                            nb::const_),
        [](RsmDirectCovarianceA& self,
           const std::shared_ptr<LocalRcConverter>& v) {
          self.coordinate_converter(v);
        },
        doc("coordinate_converter"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmDirectCovarianceA>();
  }
}
