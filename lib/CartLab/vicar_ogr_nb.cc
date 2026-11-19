// Python bindings for vicar_ogr.h, image_ground_connection.h (converted from vicar_ogr.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "vicar_ogr.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_vicar_ogr(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::VicarOgr");
    nb::class_<VicarOgr> c(m, "VicarOgr", doc(), nb::dynamic_attr(),
                           nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<VicarOgr>(); }));
    c.def("vicar_to_gtiff",
          nb::overload_cast<const VicarFile&, const std::string&>(
              &VicarOgr::vicar_to_gtiff),
          "F"_a, "Fname"_a, doc("vicar_to_gtiff"));
    c.def("vicar_to_gtiff",
          nb::overload_cast<const VicarLiteFile&, const std::string&>(
              &VicarOgr::vicar_to_gtiff),
          "F"_a, "Fname"_a, doc("vicar_to_gtiff"));
    c.def("from_vicar",
          nb::overload_cast<const VicarFile&>(&VicarOgr::from_vicar), "F"_a,
          doc("from_vicar"));
    c.def("from_vicar",
          nb::overload_cast<const VicarLiteFile&>(&VicarOgr::from_vicar), "F"_a,
          doc("from_vicar"));
    c.def("to_vicar", &VicarOgr::to_vicar, "Mi"_a, "F"_a, doc("to_vicar"));
    cxx_python_rules_nb::register_type<VicarOgr>();
  }
}
