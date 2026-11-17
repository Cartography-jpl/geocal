// Python bindings for geometric_model_image.h, image_ground_connection.h (converted from geometric_model_image.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geometric_model_image.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_geometric_model_image(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GeometricModelImage");
    nb::class_<GeometricModelImage, CalcRaster> c(m, "GeometricModelImage",
                                                  doc());
    nb::enum_<GeometricModelImage::interpolation_type>(c, "interpolation_type",
                                                       nb::is_arithmetic())
        .value("BILINEAR", GeometricModelImage::BILINEAR)
        .value("NEAREST_NEIGHBOR", GeometricModelImage::NEAREST_NEIGHBOR)
        .export_values();
    c.def(nb::new_(
              [](const std::shared_ptr<RasterImage>& Data,
                 const std::shared_ptr<GeometricModel>& Geom_model,
                 int Number_line, int Number_sample, double Fill_value,
                 GeometricModelImage::interpolation_type Interpolation_type) {
                return std::make_shared<GeometricModelImage>(
                    Data, Geom_model, Number_line, Number_sample, Fill_value,
                    Interpolation_type);
              }),
          "Data"_a, "Geom_model"_a, "Number_line"_a, "Number_sample"_a,
          "Fill_value"_a = 0.0,
          "Interpolation_type"_a = GeometricModelImage::BILINEAR);
    c.def_prop_ro("itype",
                  nb::overload_cast<>(&GeometricModelImage::itype, nb::const_),
                  doc("itype"));
    c.def_prop_ro(
        "raw_data",
        nb::overload_cast<>(&GeometricModelImage::raw_data, nb::const_),
        doc("raw_data"));
    c.def_prop_ro(
        "geometric_model",
        nb::overload_cast<>(&GeometricModelImage::geometric_model, nb::const_),
        doc("geometric_model"));
    c.def_prop_ro(
        "fill_value",
        nb::overload_cast<>(&GeometricModelImage::fill_value, nb::const_),
        doc("fill_value"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<GeometricModelImage>();
  }
}
