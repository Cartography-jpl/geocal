// Python bindings for spice_kernel_list.h (converted from spice_kernel_list.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "spice_kernel_list.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_spice_kernel_list(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SpiceKernelList");
    nb::class_<SpiceKernelList> c(m, "SpiceKernelList", doc(),
                                  nb::dynamic_attr(),
                                  nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<SpiceKernelList>(); }));
    c.def(nb::new_([](const std::vector<std::string>& Kernel_list,
                      bool Skip_load) {
            return std::make_shared<SpiceKernelList>(Kernel_list, Skip_load);
          }),
          "Kernel_list"_a, "Skip_load"_a = false);
    c.def("load_kernel",
          nb::overload_cast<bool>(&SpiceKernelList::load_kernel, nb::const_),
          "Download_from_isis_web_if_needed"_a = true, doc("load_kernel"));
    c.def_prop_rw(
        "kernel_list",
        nb::overload_cast<>(&SpiceKernelList::kernel_list, nb::const_),
        [](SpiceKernelList& self, const std::vector<std::string>& v) {
          self.kernel_list(v);
        },
        doc("kernel_list"));
    c.def_prop_ro("resolved_kernel_list",
                  &SpiceKernelList::resolved_kernel_list,
                  doc("resolved_kernel_list"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SpiceKernelList>();
  }
}
