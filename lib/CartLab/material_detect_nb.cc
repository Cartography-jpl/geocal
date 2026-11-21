// Python bindings for material_detect.h, raster_image_multi_band_variable.h, image_ground_connection.h (converted from material_detect.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "material_detect.h"
#include "raster_image_multi_band_variable.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_material_detect(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MaterialDetect");
    nb::class_<MaterialDetect, CalcRaster> c(m, "MaterialDetect", doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Pan_data,
                      const std::shared_ptr<RasterImage>& Pan_diff,
                      const std::shared_ptr<RasterImageMultiBand>& Mulspect,
                      const blitz::Array<double, 1>& Pan_diff_threshold,
                      const blitz::Array<double, 1>& Spectral_diff_threshold,
                      const blitz::Array<int, 1>& Class_priority,
                      const std::string& Ibis_fname,
                      double Pan_shadow_threshold) {
            return std::make_shared<MaterialDetect>(
                Pan_data, Pan_diff, Mulspect, Pan_diff_threshold,
                Spectral_diff_threshold, Class_priority, Ibis_fname,
                Pan_shadow_threshold);
          }),
          "Pan_data"_a, "Pan_diff"_a, "Mulspect"_a, "Pan_diff_threshold"_a,
          "Spectral_diff_threshold"_a, "Class_priority"_a, "Ibis_fname"_a,
          "Pan_shadow_threshold"_a);
    // Not "material_raster_image": the property of that name (all the
    // classes, as bands) replaced this method, which python then couldn't
    // call (Phase 10 finding 21).
    c.def("material_raster_image_for_class",
          nb::overload_cast<int>(&MaterialDetect::material_raster_image,
                                 nb::const_),
          "Class_id"_a, doc("material_raster_image"));
    c.def("closest_material_dif", &MaterialDetect::closest_material_dif,
          "Lstart"_a, "Sstart"_a, "Number_line"_a, "Number_sample"_a,
          doc("closest_material_dif"));
    c.def("material_dif", &MaterialDetect::material_dif, "Lstart"_a, "Sstart"_a,
          "Number_line"_a, "Number_sample"_a, "Class_id"_a,
          doc("material_dif"));
    c.def_prop_ro(
        "closest_material_raster_image",
        nb::overload_cast<>(&MaterialDetect::closest_material_raster_image,
                            nb::const_),
        doc("closest_material_raster_image"));
    c.def_prop_ro(
        "material_raster_image",
        nb::overload_cast<>(&MaterialDetect::material_raster_image, nb::const_),
        doc("material_raster_image"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<MaterialDetect>();
  }
}
