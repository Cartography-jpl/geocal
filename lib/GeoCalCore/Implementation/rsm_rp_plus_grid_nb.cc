// Python bindings for rsm_rp_plus_grid.h, image_ground_connection.h, coordinate_converter.h (converted from rsm_rp_plus_grid.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm_rp_plus_grid.h"
#include "image_ground_connection.h"
#include "coordinate_converter.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rsm_rp_plus_grid(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RsmRpPlusGrid");
    nb::class_<RsmRpPlusGrid, RsmBase> c(m, "RsmRpPlusGrid", doc());
    c.def(nb::new_([](const std::shared_ptr<RsmBase>& Rp,
                      const std::shared_ptr<RsmBase>& Rgrid) {
            return std::make_shared<RsmRpPlusGrid>(Rp, Rgrid);
          }),
          "Rp"_a, "Rgrid"_a);
    c.def(
        "fit",
        [](RsmRpPlusGrid& self,
           const std::shared_ptr<ImageGroundConnection>& Igc,
           const CoordinateConverter& Cconv, double Min_height,
           double Max_height, int Min_line, int Max_line, int Min_sample,
           int Max_sample, std::optional<double> Max_error) -> decltype(auto) {
          return self.fit(*Igc, Cconv, Min_height, Max_height, Min_line,
                          Max_line, Min_sample, Max_sample, Max_error);
        },
        "Igc"_a, "Cconv"_a, "Min_height"_a, "Max_height"_a, "Min_line"_a,
        "Max_line"_a, "Min_sample"_a, "Max_sample"_a, "Max_error"_a = 1.0,
        doc("fit"));
    c.def_prop_ro(
        "rational_polynomial",
        nb::overload_cast<>(&RsmRpPlusGrid::rational_polynomial, nb::const_),
        doc("rational_polynomial"));
    c.def_prop_ro(
        "correction_grid",
        nb::overload_cast<>(&RsmRpPlusGrid::correction_grid, nb::const_),
        doc("correction_grid"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmRpPlusGrid>();
  }
}
