// Python bindings for igc_simulated_ray_caster.h (converted from igc_simulated_ray_caster.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "igc_simulated_ray_caster.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_igc_simulated_ray_caster(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::IgcSimulatedRayCaster");
    nb::class_<IgcSimulatedRayCaster, CalcRaster> c(m, "IgcSimulatedRayCaster",
                                                    doc());
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc,
                      const std::shared_ptr<RasterImage>& Map_projected_image,
                      int Number_integration_step, double Raycast_resolution,
                      double Max_height, int Number_tile_line,
                      int Number_tile_sample, double Fill_value) {
            return std::make_shared<IgcSimulatedRayCaster>(
                Igc, Map_projected_image, Number_integration_step,
                Raycast_resolution, Max_height, Number_tile_line,
                Number_tile_sample, Fill_value);
          }),
          "Igc"_a, "Map_projected_image"_a, "Number_integration_step"_a = 1,
          "Raycast_resolution"_a = -1, "Max_height"_a = 10e3,
          "Number_tile_line"_a = -1, "Number_tile_sample"_a = -1,
          "Fill_value"_a = 0.0);
    c.def("_v_number_line", &IgcSimulatedRayCaster::number_line,
          doc("number_line"));
    c.def("_v_number_sample", &IgcSimulatedRayCaster::number_sample,
          doc("number_sample"));
    c.def("_v_number_tile_line", &IgcSimulatedRayCaster::number_tile_line,
          doc("number_tile_line"));
    c.def("_v_number_tile_sample", &IgcSimulatedRayCaster::number_tile_sample,
          doc("number_tile_sample"));
    c.def("_v_has_map_info",
          nb::overload_cast<>(&IgcSimulatedRayCaster::has_map_info, nb::const_),
          doc("has_map_info"));
    c.def("_v_map_info", &IgcSimulatedRayCaster::map_info, doc("map_info"));
    c.def("_v_grid_center_line_resolution",
          &IgcSimulatedRayCaster::grid_center_line_resolution,
          doc("grid_center_line_resolution"));
    c.def("_v_grid_center_sample_resolution",
          &IgcSimulatedRayCaster::grid_center_sample_resolution,
          doc("grid_center_sample_resolution"));
    c.def("_v_has_rpc",
          nb::overload_cast<>(&IgcSimulatedRayCaster::has_rpc, nb::const_),
          doc("has_rpc"));
    c.def("_v_rpc", &IgcSimulatedRayCaster::rpc_ptr, doc("rpc_ptr"));
    c.def("_v_has_rsm",
          nb::overload_cast<>(&IgcSimulatedRayCaster::has_rsm, nb::const_),
          doc("has_rsm"));
    c.def("_v_rsm", &IgcSimulatedRayCaster::rsm, doc("rsm"));
    c.def_prop_ro("igc",
                  nb::overload_cast<>(&IgcSimulatedRayCaster::igc, nb::const_),
                  doc("igc"));
    c.def_prop_ro(
        "number_integration_step",
        nb::overload_cast<>(&IgcSimulatedRayCaster::number_integration_step,
                            nb::const_),
        doc("number_integration_step"));
    c.def_prop_ro(
        "fill_value",
        nb::overload_cast<>(&IgcSimulatedRayCaster::fill_value, nb::const_),
        doc("fill_value"));
    c.def_prop_ro(
        "max_height",
        nb::overload_cast<>(&IgcSimulatedRayCaster::max_height, nb::const_),
        doc("max_height"));
    c.def_prop_ro("raycast_resolution",
                  nb::overload_cast<>(
                      &IgcSimulatedRayCaster::raycast_resolution, nb::const_),
                  doc("raycast_resolution"));
    c.def_prop_ro("map_projected_image",
                  nb::overload_cast<>(
                      &IgcSimulatedRayCaster::map_projected_image, nb::const_),
                  doc("map_projected_image"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<IgcSimulatedRayCaster>();
  }
}
