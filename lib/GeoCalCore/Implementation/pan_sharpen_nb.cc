// Python bindings for pan_sharpen.h, image_ground_connection.h (converted from pan_sharpen.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "pan_sharpen.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_pan_sharpen(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::PanSharpen");
    nb::class_<PanSharpen, CalcRasterMultiBand> c(m, "PanSharpen", doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Pan,
                      const std::shared_ptr<RasterImageMultiBand>& Mul,
                      bool Force_rpc, bool Log_progress) {
            return std::make_shared<PanSharpen>(Pan, Mul, Force_rpc,
                                                Log_progress);
          }),
          "Pan"_a, "Mul"_a, "Force_rpc"_a = false, "Log_progress"_a = true);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<PanSharpen>();
  }
}
