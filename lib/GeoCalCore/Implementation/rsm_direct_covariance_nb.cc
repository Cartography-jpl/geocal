// Python bindings for rsm_direct_covariance.h (converted from rsm_direct_covariance.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm_direct_covariance.h"
#include <utility>

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rsm_direct_covariance(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RsmDirectCovariance");
    nb::class_<RsmDirectCovariance> c(m, "RsmDirectCovariance", doc(),
                                      nb::dynamic_attr(),
                                      nb::is_weak_referenceable());
    c.def("base_tre_string", &RsmDirectCovariance::base_tre_string,
          doc("base_tre_string"));
    c.def(
        "base_read_tre_string",
        [](RsmDirectCovariance& self, nb::object In) -> decltype(auto) {
          cxx_python_rules_nb::py_istream In_is(std::move(In));
          return self.base_read_tre_string(In_is);
        },
        "In"_a, doc("base_read_tre_string"));
    c.def_prop_rw(
        "image_identifier",
        nb::overload_cast<>(&RsmDirectCovariance::image_identifier, nb::const_),
        [](RsmDirectCovariance& self, const std::string& v) {
          self.image_identifier(v);
        },
        doc("image_identifier"));
    c.def_prop_rw(
        "rsm_support_data_edition",
        nb::overload_cast<>(&RsmDirectCovariance::rsm_support_data_edition,
                            nb::const_),
        [](RsmDirectCovariance& self, const std::string& v) {
          self.rsm_support_data_edition(v);
        },
        doc("rsm_support_data_edition"));
    c.def_prop_rw(
        "triangulation_id",
        nb::overload_cast<>(&RsmDirectCovariance::triangulation_id, nb::const_),
        [](RsmDirectCovariance& self, const std::string& v) {
          self.triangulation_id(v);
        },
        doc("triangulation_id"));
    c.def_prop_rw(
        "naif_code",
        nb::overload_cast<>(&RsmDirectCovariance::naif_code, nb::const_),
        [](RsmDirectCovariance& self, const int& v) { self.naif_code(v); },
        doc("naif_code"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmDirectCovariance>();
  }
}
