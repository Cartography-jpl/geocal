// Python bindings for rsm_indirect_covariance.h (converted from rsm_indirect_covariance.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm_indirect_covariance.h"
#include <utility>

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

namespace {
class PyRsmIndirectCovariance : public RsmIndirectCovariance {
public:
  NB_TRAMPOLINE(RsmIndirectCovariance);
  std::string desc() const override { NB_OVERRIDE_NAME("desc", desc); }
};
}

void init_rsm_indirect_covariance(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RsmIndirectCovariance");
    nb::class_<RsmIndirectCovariance, PyRsmIndirectCovariance> c(
        m, "RsmIndirectCovariance", doc(), nb::dynamic_attr(),
        nb::is_weak_referenceable());
    c.def("base_tre_string", &RsmIndirectCovariance::base_tre_string,
          doc("base_tre_string"));
    c.def(
        "desc",
        [](const RsmIndirectCovariance& self) -> decltype(auto) {
          if(dynamic_cast<const PyRsmIndirectCovariance*>(&self))
            return self.RsmIndirectCovariance::desc();
          return self.desc();
        },
        doc("desc"));
    c.def(
        "base_read_tre_string",
        [](RsmIndirectCovariance& self, nb::object In) -> decltype(auto) {
          cxx_python_rules_nb::py_istream In_is(std::move(In));
          return self.base_read_tre_string(In_is);
        },
        "In"_a, doc("base_read_tre_string"));
    c.def_prop_rw(
        "image_identifier",
        nb::overload_cast<>(&RsmIndirectCovariance::image_identifier,
                            nb::const_),
        [](RsmIndirectCovariance& self, const std::string& v) {
          self.image_identifier(v);
        },
        doc("image_identifier"));
    c.def_prop_rw(
        "rsm_support_data_edition",
        nb::overload_cast<>(&RsmIndirectCovariance::rsm_support_data_edition,
                            nb::const_),
        [](RsmIndirectCovariance& self, const std::string& v) {
          self.rsm_support_data_edition(v);
        },
        doc("rsm_support_data_edition"));
    c.def_prop_rw(
        "triangulation_id",
        nb::overload_cast<>(&RsmIndirectCovariance::triangulation_id,
                            nb::const_),
        [](RsmIndirectCovariance& self, const std::string& v) {
          self.triangulation_id(v);
        },
        doc("triangulation_id"));
    c.def_prop_rw(
        "naif_code",
        nb::overload_cast<>(&RsmIndirectCovariance::naif_code, nb::const_),
        [](RsmIndirectCovariance& self, const int& v) { self.naif_code(v); },
        doc("naif_code"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmIndirectCovariance>();
    cxx_python_rules_nb::register_alias<PyRsmIndirectCovariance,
                                        RsmIndirectCovariance>();
  }
}
