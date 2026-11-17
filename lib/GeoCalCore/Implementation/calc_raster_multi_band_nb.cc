// Python bindings for calc_raster_multi_band.h, image_ground_connection.h (converted from calc_raster_multi_band.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "calc_raster_multi_band.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

namespace {
class PyCalcRasterMultiBand : public CalcRasterMultiBand {
public:
  NB_TRAMPOLINE(CalcRasterMultiBand);
  PyCalcRasterMultiBand() : CalcRasterMultiBand() {}
  std::shared_ptr<RasterImage> raster_image_ptr(int band) const override { NB_OVERRIDE_NAME("raster_image_ptr", raster_image_ptr, band); }
};
}

CXX_PYTHON_RULES_NB_DIRECTOR_SERIALIZATION(PyCalcRasterMultiBand, CalcRasterMultiBand, CalcRasterMultiBand)

void init_calc_raster_multi_band(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::CalcRasterMultiBand");
    nb::class_<CalcRasterMultiBand, RasterImageMultiBandVariable, PyCalcRasterMultiBand> c(m, "CalcRasterMultiBand", doc());
    c.def("raster_image_ptr", [](const CalcRasterMultiBand& self, int band) -> decltype(auto) {  if(dynamic_cast<const PyCalcRasterMultiBand*>(&self)) return self.CalcRasterMultiBand::raster_image_ptr(band); return self.raster_image_ptr(band); }, "band"_a, doc("raster_image_ptr"));
    c.def_prop_ro("data", nb::overload_cast<>(&CalcRasterMultiBand::data_ptr), doc("data_ptr"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CalcRasterMultiBand>();
    cxx_python_rules_nb::register_alias<PyCalcRasterMultiBand, CalcRasterMultiBand>();
  }
}
