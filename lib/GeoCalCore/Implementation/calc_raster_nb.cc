// Python bindings for calc_raster.h, image_ground_connection.h (converted from calc_raster.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "calc_raster.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

namespace {
class PyCalcRaster : public CalcRaster {
public:
  NB_TRAMPOLINE(CalcRaster);
  PyCalcRaster() : CalcRaster() {}
  void change_to_geodetic360() override { NB_OVERRIDE_NAME("change_to_geodetic360", change_to_geodetic360); }
  void change_to_geodetic() override { NB_OVERRIDE_NAME("change_to_geodetic", change_to_geodetic); }
};
}

CXX_PYTHON_RULES_NB_DIRECTOR_SERIALIZATION(PyCalcRaster, CalcRaster, CalcRaster)

void init_calc_raster(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::CalcRaster");
    nb::class_<CalcRaster, RasterImageVariable, PyCalcRaster> c(m, "CalcRaster", doc());
    c.def_prop_ro("data", nb::overload_cast<>(&CalcRaster::data_ptr), doc("data_ptr"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CalcRaster>();
    cxx_python_rules_nb::register_alias<PyCalcRaster, CalcRaster>();
  }
}
