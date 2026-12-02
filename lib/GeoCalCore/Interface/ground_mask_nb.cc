// Python bindings for ground_mask.h (converted from ground_mask.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "ground_mask.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// Vector_GroundMask pickles as a list (pickle_vector where it is bound),
// not as SWIG's %pickle_serialization.
void init_ground_mask(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GroundMask");
    nb::class_<GroundMask> c(m, "GroundMask", doc(), nb::dynamic_attr(),
                             nb::is_weak_referenceable());
    c.def("mask", &GroundMask::mask, "Gc"_a, doc("mask"));
    c.def("region_masked", &GroundMask::region_masked, "Ulc"_a, "Lrc"_a,
          doc("region_masked"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<GroundMask>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::CombinedGroundMask");
    nb::class_<CombinedGroundMask, GroundMask> c(m, "CombinedGroundMask",
                                                 doc());
    c.def(nb::new_([]() { return std::make_shared<CombinedGroundMask>(); }));
    c.def(nb::new_([](const std::vector<std::shared_ptr<GroundMask>>& Ml) {
            return std::make_shared<CombinedGroundMask>(Ml);
          }),
          "Ml"_a);
    c.def("mask", &CombinedGroundMask::mask, "Gc"_a, doc("mask"));
    c.def("region_masked", &CombinedGroundMask::region_masked, "Ulc"_a, "Lrc"_a,
          doc("region_masked"));
    c.def_rw("mask_list", &CombinedGroundMask::mask_list);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CombinedGroundMask>();
  }
  {
    auto c = cxx_python_rules_nb::unhashable(
        nb::bind_vector<std::vector<std::shared_ptr<GroundMask>>>(
            m, "Vector_GroundMask", nb::dynamic_attr(),
            nb::is_weak_referenceable()));
    cxx_python_rules_nb::pickle_vector(c);
  }
}
