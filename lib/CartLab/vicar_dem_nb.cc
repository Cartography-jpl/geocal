// Python bindings for vicar_dem.h, ecr.h, image_ground_connection.h (converted from vicar_dem.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "vicar_dem.h"
#include "ecr.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_vicar_dem(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::VicarDem");
    nb::class_<VicarDem, DemTiledFile> c(m, "VicarDem", doc());
    c.def(nb::new_([](const std::string& Fname, bool Outside_dem_is_error,
                      int Number_line_per_tile, int Number_tile) {
            return std::make_shared<VicarDem>(
                Fname, Outside_dem_is_error, Number_line_per_tile, Number_tile);
          }),
          "Fname"_a, "Outside_dem_is_error"_a = false,
          "Number_line_per_tile"_a = 100, "Number_tile"_a = 4);
    c.def(nb::new_([](const std::string& Fname, bool Outside_dem_is_error,
                      int Number_line_per_tile, int Number_tile,
                      const std::shared_ptr<Datum>& D) {
            return std::make_shared<VicarDem>(Fname, Outside_dem_is_error,
                                              Number_line_per_tile, Number_tile,
                                              D);
          }),
          "Fname"_a, "Outside_dem_is_error"_a, "Number_line_per_tile"_a,
          "Number_tile"_a, "D"_a);
    c.def(nb::new_([](int Instance, bool Outside_dem_is_error,
                      int Number_line_per_tile, int Number_tile,
                      const std::string& Name) {
            return std::make_shared<VicarDem>(Instance, Outside_dem_is_error,
                                              Number_line_per_tile, Number_tile,
                                              Name);
          }),
          "Instance"_a, "Outside_dem_is_error"_a = false,
          "Number_line_per_tile"_a = 100, "Number_tile"_a = 4,
          "Name"_a = "INP");
    c.def(
        nb::new_([](int Instance, bool Outside_dem_is_error,
                    int Number_line_per_tile, int Number_tile,
                    const std::string& Name, const std::shared_ptr<Datum>& D) {
          return std::make_shared<VicarDem>(Instance, Outside_dem_is_error,
                                            Number_line_per_tile, Number_tile,
                                            Name, D);
        }),
        "Instance"_a, "Outside_dem_is_error"_a, "Number_line_per_tile"_a,
        "Number_tile"_a, "Name"_a, "D"_a);
    c.def("elevation", &VicarDem::elevation, "Y_index"_a, "X_index"_a,
          doc("elevation"));
    c.def_prop_ro("vicar_file",
                  nb::overload_cast<>(&VicarDem::vicar_file_ptr, nb::const_),
                  doc("vicar_file_ptr"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<VicarDem>();
  }
}
