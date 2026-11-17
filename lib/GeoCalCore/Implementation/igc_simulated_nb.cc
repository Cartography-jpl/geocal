// Python bindings for igc_simulated.h (converted from igc_simulated.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "igc_simulated.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_igc_simulated(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::IgcSimulated");
    nb::class_<IgcSimulated, CalcRaster> c(m, "IgcSimulated", doc());
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc,
                      const std::shared_ptr<RasterImage>& Map_projected_image,
                      int Avg_fact, bool Read_into_memory, int Number_tile_line,
                      int Number_tile_sample, double Fill_value) {
            return std::make_shared<IgcSimulated>(
                Igc, Map_projected_image, Avg_fact, Read_into_memory,
                Number_tile_line, Number_tile_sample, Fill_value);
          }),
          "Igc"_a, "Map_projected_image"_a, "Avg_fact"_a = -1,
          "Read_into_memory"_a = true, "Number_tile_line"_a = -1,
          "Number_tile_sample"_a = -1, "Fill_value"_a = 0.0);
    c.def("_v_number_line", &IgcSimulated::number_line, doc("number_line"));
    c.def("_v_number_sample", &IgcSimulated::number_sample,
          doc("number_sample"));
    c.def("_v_number_tile_line", &IgcSimulated::number_tile_line,
          doc("number_tile_line"));
    c.def("_v_number_tile_sample", &IgcSimulated::number_tile_sample,
          doc("number_tile_sample"));
    c.def("_v_has_map_info",
          nb::overload_cast<>(&IgcSimulated::has_map_info, nb::const_),
          doc("has_map_info"));
    c.def("_v_map_info", &IgcSimulated::map_info, doc("map_info"));
    c.def("_v_grid_center_line_resolution",
          &IgcSimulated::grid_center_line_resolution,
          doc("grid_center_line_resolution"));
    c.def("_v_grid_center_sample_resolution",
          &IgcSimulated::grid_center_sample_resolution,
          doc("grid_center_sample_resolution"));
    c.def("_v_has_rpc", nb::overload_cast<>(&IgcSimulated::has_rpc, nb::const_),
          doc("has_rpc"));
    c.def("_v_rpc", &IgcSimulated::rpc_ptr, doc("rpc_ptr"));
    c.def("_v_has_rsm", nb::overload_cast<>(&IgcSimulated::has_rsm, nb::const_),
          doc("has_rsm"));
    c.def("_v_rsm", &IgcSimulated::rsm, doc("rsm"));
    c.def_prop_ro("igc", nb::overload_cast<>(&IgcSimulated::igc, nb::const_),
                  doc("igc"));
    c.def_prop_ro("avg_factor",
                  nb::overload_cast<>(&IgcSimulated::avg_factor, nb::const_),
                  doc("avg_factor"));
    c.def_prop_ro("fill_value",
                  nb::overload_cast<>(&IgcSimulated::fill_value, nb::const_),
                  doc("fill_value"));
    c.def_prop_ro(
        "read_into_memory",
        nb::overload_cast<>(&IgcSimulated::read_into_memory, nb::const_),
        doc("read_into_memory"));
    c.def_prop_ro(
        "map_projected_image",
        nb::overload_cast<>(&IgcSimulated::map_projected_image, nb::const_),
        doc("map_projected_image"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_init(
        c, 1,
        {"igc", "map_projected_image", "avg_factor", "read_into_memory",
         "number_tile_line", "number_tile_sample", "fill_value"});
    cxx_python_rules_nb::register_type<IgcSimulated>();
  }
}
