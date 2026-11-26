// Python bindings for pos_export_orbit.h (converted from pos_export_orbit.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "pos_export_orbit.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_pos_export_orbit(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::PosExportOrbit");
    nb::class_<PosExportOrbit, OrbitQuaternionList> c(m, "PosExportOrbit",
                                                      doc());
    c.def(nb::new_([](const std::string& Fname, const Time& Epoch) {
            return std::make_shared<PosExportOrbit>(Fname, Epoch);
          }),
          "Fname"_a, "Epoch"_a);
    c.def("aircraft_orbit_data", &PosExportOrbit::aircraft_orbit_data, "T"_a,
          doc("aircraft_orbit_data"));
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(&PosExportOrbit::file_name, nb::const_),
                  doc("file_name"));
    c.def_prop_ro("resolved_file_name", &PosExportOrbit::resolved_file_name,
                  doc("resolved_file_name"));
    c.def_prop_ro("file_epoch",
                  nb::overload_cast<>(&PosExportOrbit::file_epoch, nb::const_),
                  doc("file_epoch"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<PosExportOrbit>();
  }
}
