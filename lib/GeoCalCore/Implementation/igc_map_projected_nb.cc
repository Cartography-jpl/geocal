// Python bindings for igc_map_projected.h (converted from igc_map_projected.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "igc_map_projected.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_igc_map_projected(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::IgcMapProjected");
    nb::class_<IgcMapProjected, CalcRaster> c(m, "IgcMapProjected", doc());
    c.def(nb::new_([](const MapInfo& Mi,
                      const std::shared_ptr<ImageGroundConnection>& Igc,
                      int Grid_spacing, int Avg_fact, bool Read_into_memory,
                      int Number_tile_line, int Number_tile_sample,
                      double Fill_value) {
            return std::make_shared<IgcMapProjected>(
                Mi, Igc, Grid_spacing, Avg_fact, Read_into_memory,
                Number_tile_line, Number_tile_sample, Fill_value);
          }),
          "Mi"_a, "Igc"_a, "Grid_spacing"_a = 1, "Avg_fact"_a = -1,
          "Read_into_memory"_a = true, "Number_tile_line"_a = -1,
          "Number_tile_sample"_a = -1, "Fill_value"_a = 0.0);
    c.def_prop_ro(
        "igc_original",
        nb::overload_cast<>(&IgcMapProjected::igc_original, nb::const_),
        doc("igc_original"));
    // Runs on the ThreadPool, so it releases the GIL. When it runs
    // serially because a python subclass is used, the trampoline takes
    // the GIL back.
    c.def("read_double_parallel", &IgcMapProjected::read_double_parallel,
          "Lstart"_a, "Sstart"_a, "Number_line"_a, "Number_sample"_a,
          "Number_task"_a = -1, nb::call_guard<nb::gil_scoped_release>(),
          doc("read_double_parallel"));
    c.def_prop_ro("avg_factor",
                  nb::overload_cast<>(&IgcMapProjected::avg_factor, nb::const_),
                  doc("avg_factor"));
    c.def_prop_ro(
        "grid_spacing",
        nb::overload_cast<>(&IgcMapProjected::grid_spacing, nb::const_),
        doc("grid_spacing"));
    c.def_prop_ro("fill_value",
                  nb::overload_cast<>(&IgcMapProjected::fill_value, nb::const_),
                  doc("fill_value"));
    c.def_prop_ro(
        "read_into_memory",
        nb::overload_cast<>(&IgcMapProjected::read_into_memory, nb::const_),
        doc("read_into_memory"));
    // Two Printable bases (CalcRaster's and IgcMapProjectedBase's).
    cxx_python_rules_nb::printable_via<IgcMapProjectedBase>(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<IgcMapProjected>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::IgcMapProjectedMultiBand");
    nb::class_<IgcMapProjectedMultiBand, CalcRasterMultiBand> c(
        m, "IgcMapProjectedMultiBand", doc());
    c.def(nb::new_([](const MapInfo& Mi,
                      const std::shared_ptr<ImageGroundConnection>& Igc,
                      int Grid_spacing, int Avg_fact, bool Read_into_memory,
                      int Number_tile_line, int Number_tile_sample,
                      double Fill_value) {
            return std::make_shared<IgcMapProjectedMultiBand>(
                Mi, Igc, Grid_spacing, Avg_fact, Read_into_memory,
                Number_tile_line, Number_tile_sample, Fill_value);
          }),
          "Mi"_a, "Igc"_a, "Grid_spacing"_a = 1, "Avg_fact"_a = -1,
          "Read_into_memory"_a = true, "Number_tile_line"_a = -1,
          "Number_tile_sample"_a = -1, "Fill_value"_a = 0.0);
    c.def_prop_ro("igc_original",
                  nb::overload_cast<>(&IgcMapProjectedMultiBand::igc_original,
                                      nb::const_),
                  doc("igc_original"));
    c.def_prop_ro(
        "avg_factor",
        nb::overload_cast<>(&IgcMapProjectedMultiBand::avg_factor, nb::const_),
        doc("avg_factor"));
    c.def_prop_ro("grid_spacing",
                  nb::overload_cast<>(&IgcMapProjectedMultiBand::grid_spacing,
                                      nb::const_),
                  doc("grid_spacing"));
    c.def_prop_ro(
        "fill_value",
        nb::overload_cast<>(&IgcMapProjectedMultiBand::fill_value, nb::const_),
        doc("fill_value"));
    c.def_prop_ro("read_into_memory",
                  nb::overload_cast<>(
                      &IgcMapProjectedMultiBand::read_into_memory, nb::const_),
                  doc("read_into_memory"));
    // Two Printable bases (CalcRaster's and IgcMapProjectedBase's).
    cxx_python_rules_nb::printable_via<IgcMapProjectedBase>(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<IgcMapProjectedMultiBand>();
  }
}
