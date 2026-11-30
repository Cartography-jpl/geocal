// Python bindings for raster_averaged.h, image_ground_connection.h (converted from raster_averaged.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_nb_extras.h"
#include "raster_averaged.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_raster_averaged(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RasterAveraged");
    nb::class_<RasterAveraged, CalcRaster> c(m, "RasterAveraged", doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Data,
                      int Number_line_per_pixel, int Number_sample_per_pixel,
                      bool Ignore_zero) {
            return std::make_shared<RasterAveraged>(Data, Number_line_per_pixel,
                                                    Number_sample_per_pixel,
                                                    Ignore_zero);
          }),
          "Data"_a, "Number_line_per_pixel"_a, "Number_sample_per_pixel"_a,
          "Ignore_zero"_a = false);
    c.def_prop_ro("high_resolution_image",
                  nb::overload_cast<>(
                      &RasterAveraged::high_resolution_image_ptr, nb::const_),
                  doc("high_resolution_image_ptr"));
    c.def_prop_ro(
        "number_line_per_pixel",
        nb::overload_cast<>(&RasterAveraged::number_line_per_pixel, nb::const_),
        doc("number_line_per_pixel"));
    c.def_prop_ro("number_sample_per_pixel",
                  nb::overload_cast<>(&RasterAveraged::number_sample_per_pixel,
                                      nb::const_),
                  doc("number_sample_per_pixel"));
    c.def_prop_ro("ignore_zero",
                  nb::overload_cast<>(&RasterAveraged::ignore_zero, nb::const_),
                  doc("ignore_zero"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RasterAveraged>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::RasterAveragedMultiBand");
    nb::class_<RasterAveragedMultiBand, CalcRasterMultiBand> c(
        m, "RasterAveragedMultiBand", doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImageMultiBand>& Data,
                      int Number_line_per_pixel, int Number_sample_per_pixel,
                      bool Ignore_zero) {
            return std::make_shared<RasterAveragedMultiBand>(
                Data, Number_line_per_pixel, Number_sample_per_pixel,
                Ignore_zero);
          }),
          "Data"_a, "Number_line_per_pixel"_a, "Number_sample_per_pixel"_a,
          "Ignore_zero"_a = false);
    c.def_prop_ro(
        "high_resolution_image",
        nb::overload_cast<>(&RasterAveragedMultiBand::high_resolution_image_ptr,
                            nb::const_),
        doc("high_resolution_image_ptr"));
    c.def_prop_ro(
        "number_line_per_pixel",
        nb::overload_cast<>(&RasterAveragedMultiBand::number_line_per_pixel,
                            nb::const_),
        doc("number_line_per_pixel"));
    c.def_prop_ro(
        "number_sample_per_pixel",
        nb::overload_cast<>(&RasterAveragedMultiBand::number_sample_per_pixel,
                            nb::const_),
        doc("number_sample_per_pixel"));
    c.def_prop_ro(
        "ignore_zero",
        nb::overload_cast<>(&RasterAveragedMultiBand::ignore_zero, nb::const_),
        doc("ignore_zero"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RasterAveragedMultiBand>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ImageMaskAveraged");
    nb::class_<ImageMaskAveraged, ImageMask> c(m, "ImageMaskAveraged", doc());
    c.def(nb::new_([](const std::shared_ptr<ImageMask>& Data,
                      int Number_line_per_pixel, int Number_sample_per_pixel) {
            return std::make_shared<ImageMaskAveraged>(
                Data, Number_line_per_pixel, Number_sample_per_pixel);
          }),
          "Data"_a, "Number_line_per_pixel"_a, "Number_sample_per_pixel"_a);
    c.def("mask", &ImageMaskAveraged::mask, "Line"_a, "Sample"_a, doc("mask"));
    c.def_prop_ro(
        "high_resolution_image_mask",
        nb::overload_cast<>(&ImageMaskAveraged::high_resolution_image_mask_ptr,
                            nb::const_),
        doc("high_resolution_image_mask_ptr"));
    c.def_prop_ro("number_line_per_pixel",
                  nb::overload_cast<>(&ImageMaskAveraged::number_line_per_pixel,
                                      nb::const_),
                  doc("number_line_per_pixel"));
    c.def_prop_ro("number_sample_per_pixel",
                  nb::overload_cast<>(
                      &ImageMaskAveraged::number_sample_per_pixel, nb::const_),
                  doc("number_sample_per_pixel"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ImageMaskAveraged>();
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): ImageGroundConnection; their methods are bound here.
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::AveragedImageGroundConnection");
    nb::class_<AveragedImageGroundConnection> c(
        m, "AveragedImageGroundConnection", doc(), nb::dynamic_attr(),
        nb::is_weak_referenceable());
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc,
                      int Number_line_per_pixel, int Number_sample_per_pixel,
                      bool In_memory, bool Ignore_zero) {
            return std::make_shared<AveragedImageGroundConnection>(
                Igc, Number_line_per_pixel, Number_sample_per_pixel, In_memory,
                Ignore_zero);
          }),
          "Igc"_a, "Number_line_per_pixel"_a, "Number_sample_per_pixel"_a,
          "In_memory"_a = false, "Ignore_zero"_a = false);
    c.def("ground_coordinate_dem",
          &AveragedImageGroundConnection::ground_coordinate_dem, "Ic"_a, "D"_a,
          doc("ground_coordinate_dem"));
    c.def("image_coordinate", &AveragedImageGroundConnection::image_coordinate,
          "Gc"_a, doc("image_coordinate"));
    c.def("cf_look_vector_lv",
          nb::overload_cast<const ImageCoordinate&>(
              &AveragedImageGroundConnection::cf_look_vector_lv, nb::const_),
          "Ic"_a, doc("cf_look_vector_lv"));
    c.def("cf_look_vector_pos",
          nb::overload_cast<const ImageCoordinate&>(
              &AveragedImageGroundConnection::cf_look_vector_pos, nb::const_),
          "Ic"_a, doc("cf_look_vector_pos"));
    c.def("collinearity_residual",
          &AveragedImageGroundConnection::collinearity_residual, "Gc"_a,
          "Ic_actual"_a, doc("collinearity_residual"));
    c.def("collinearity_residual_jacobian",
          &AveragedImageGroundConnection::collinearity_residual_jacobian,
          "Gc"_a, "Ic_actual"_a, doc("collinearity_residual_jacobian"));
    c.def(
        "compare_igc",
        [](const AveragedImageGroundConnection& self,
           const std::shared_ptr<ImageGroundConnection>& Igc,
           int Number_line_spacing, int Number_sample_spacing, double Height) {
          blitz::Array<double, 2> out0{};
          blitz::Array<double, 2> out1{};
          blitz::Array<double, 2> out2{};
          blitz::Array<double, 2> out3{};
          blitz::Array<double, 2> out4{};
          self.compare_igc(*Igc, Number_line_spacing, Number_sample_spacing,
                           Height, out0, out1, out2, out3, out4);
          return nb::make_tuple(out0, out1, out2, out3, out4);
        },
        "Igc"_a, "Number_line_spacing"_a, "Number_sample_spacing"_a, "Height"_a,
        doc("compare_igc"));
    c.def("ground_coordinate",
          &AveragedImageGroundConnection::ground_coordinate, "Ic"_a,
          doc("ground_coordinate"));
    c.def("ground_coordinate_approx_height",
          &AveragedImageGroundConnection::ground_coordinate_approx_height,
          "Ic"_a, "H"_a, doc("ground_coordinate_approx_height"));
    c.def(
        "image_coordinate_with_status",
        [](const AveragedImageGroundConnection& self,
           const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_with_status(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_with_status"));
    c.def(
        "image_coordinate_extended",
        [](const AveragedImageGroundConnection& self,
           const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_extended(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_extended"));
    c.def("image_coordinate_jac_cf",
          &AveragedImageGroundConnection::image_coordinate_jac_cf, "Gc"_a,
          doc("image_coordinate_jac_cf"));
    c.def("image_coordinate_jac_cf_fd",
          &AveragedImageGroundConnection::image_coordinate_jac_cf_fd, "Gc"_a,
          "Step_size"_a, doc("image_coordinate_jac_cf_fd"));
    c.def("image_coordinate_jac_parm",
          &AveragedImageGroundConnection::image_coordinate_jac_parm, "Gc"_a,
          doc("image_coordinate_jac_parm"));
    c.def("image_coordinate_jac_parm_fd",
          &AveragedImageGroundConnection::image_coordinate_jac_parm_fd, "Gc"_a,
          "Eps"_a, doc("image_coordinate_jac_parm_fd"));
    c.def("cover", &AveragedImageGroundConnection::cover, "Mi"_a,
          "boundary"_a = 0, doc("cover"));
    c.def("notify_change", &AveragedImageGroundConnection::notify_change,
          doc("notify_change"));
    c.def("pixel_time", &AveragedImageGroundConnection::pixel_time, "Ic"_a,
          doc("pixel_time"));
    c.def("resolution_meter",
          nb::overload_cast<const ImageCoordinate&>(
              &AveragedImageGroundConnection::resolution_meter, nb::const_),
          "Ic"_a, doc("resolution_meter"));
    c.def("footprint_resolution_line",
          &AveragedImageGroundConnection::footprint_resolution_line, "Line"_a,
          "Sample"_a, doc("footprint_resolution_line"));
    c.def("footprint_resolution_sample",
          &AveragedImageGroundConnection::footprint_resolution_sample, "Line"_a,
          "Sample"_a, doc("footprint_resolution_sample"));
    c.def("cf_look_vector_arr",
          &AveragedImageGroundConnection::cf_look_vector_arr, "ln_start"_a,
          "smp_start"_a, "nline"_a, "nsamp"_a, "nsubpixel_line"_a = 1,
          "nsubpixel_sample"_a = 1, "nintegration_step"_a = 1,
          doc("cf_look_vector_arr"));
    c.def("__dem",
          nb::overload_cast<const std::shared_ptr<Dem>&>(
              &AveragedImageGroundConnection::dem),
          "D"_a, doc("dem"));
    // dem: a settable property, as ImageGroundConnection's.
    c.def_prop_rw(
        "dem",
        [](const AveragedImageGroundConnection& self) {
          return self.dem_ptr();
        },
        [](AveragedImageGroundConnection& self, const std::shared_ptr<Dem>& D) {
          self.dem(D);
        },
        doc("dem_ptr"));
    c.def("add_identity_gradient",
          &AveragedImageGroundConnection::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_ro(
        "original_image_ground_connection",
        nb::overload_cast<>(
            &AveragedImageGroundConnection::original_image_ground_connection,
            nb::const_),
        doc("original_image_ground_connection"));
    c.def_prop_ro(
        "number_line_per_pixel",
        nb::overload_cast<>(
            &AveragedImageGroundConnection::number_line_per_pixel, nb::const_),
        doc("number_line_per_pixel"));
    c.def_prop_ro("number_sample_per_pixel",
                  nb::overload_cast<>(
                      &AveragedImageGroundConnection::number_sample_per_pixel,
                      nb::const_),
                  doc("number_sample_per_pixel"));
    c.def_prop_ro("ignore_zero",
                  nb::overload_cast<>(
                      &AveragedImageGroundConnection::ignore_zero, nb::const_),
                  doc("ignore_zero"));
    c.def_prop_ro("in_memory",
                  nb::overload_cast<>(&AveragedImageGroundConnection::in_memory,
                                      nb::const_),
                  doc("in_memory"));
    c.def_prop_ro("naif_code",
                  nb::overload_cast<>(&AveragedImageGroundConnection::naif_code,
                                      nb::const_),
                  doc("naif_code"));
    c.def_prop_ro(
        "cartesian_fixed",
        nb::overload_cast<>(&AveragedImageGroundConnection::cartesian_fixed,
                            nb::const_),
        doc("cartesian_fixed"));
    c.def_prop_rw(
        "image",
        nb::overload_cast<>(&AveragedImageGroundConnection::image, nb::const_),
        [](AveragedImageGroundConnection& self,
           const std::shared_ptr<RasterImage>& v) { self.image(v); },
        nb::for_setter(nb::arg("value").none()), doc("image"));
    c.def_prop_rw(
        "image_multi_band",
        nb::overload_cast<>(&AveragedImageGroundConnection::image_multi_band,
                            nb::const_),
        [](AveragedImageGroundConnection& self,
           const std::shared_ptr<RasterImageMultiBand>& v) {
          self.image_multi_band(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image_multi_band"));
    c.def_prop_rw(
        "image_mask",
        nb::overload_cast<>(&AveragedImageGroundConnection::image_mask,
                            nb::const_),
        [](AveragedImageGroundConnection& self,
           const std::shared_ptr<ImageMask>& v) { self.image_mask(v); },
        nb::for_setter(nb::arg("value").none()), doc("image_mask"));
    c.def_prop_rw(
        "ground_mask",
        nb::overload_cast<>(&AveragedImageGroundConnection::ground_mask,
                            nb::const_),
        [](AveragedImageGroundConnection& self,
           const std::shared_ptr<GroundMask>& v) { self.ground_mask(v); },
        nb::for_setter(nb::arg("value").none()), doc("ground_mask"));
    c.def_prop_ro("number_line",
                  nb::overload_cast<>(
                      &AveragedImageGroundConnection::number_line, nb::const_),
                  doc("number_line"));
    c.def_prop_ro(
        "number_sample",
        nb::overload_cast<>(&AveragedImageGroundConnection::number_sample,
                            nb::const_),
        doc("number_sample"));
    c.def_prop_ro("number_band",
                  nb::overload_cast<>(
                      &AveragedImageGroundConnection::number_band, nb::const_),
                  doc("number_band"));
    c.def_prop_rw(
        "title",
        nb::overload_cast<>(&AveragedImageGroundConnection::title, nb::const_),
        [](AveragedImageGroundConnection& self, const std::string& v) {
          self.title(v);
        },
        doc("title"));
    c.def_prop_ro("has_time",
                  nb::overload_cast<>(&AveragedImageGroundConnection::has_time,
                                      nb::const_),
                  doc("has_time"));
    c.def("_v_parameter",
          nb::overload_cast<>(&AveragedImageGroundConnection::parameter,
                              nb::const_));
    c.def(
        "_v_parameter",
        [](AveragedImageGroundConnection& self,
           const blitz::Array<double, 1>& v) { self.parameter(v); },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          nb::overload_cast<>(
              &AveragedImageGroundConnection::parameter_with_derivative,
              nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](AveragedImageGroundConnection& self, const ArrayAd<double, 1>& v) {
          self.parameter_with_derivative(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_with_derivative",
        [](nb::handle self) {
          return self.attr("_v_parameter_with_derivative")();
        },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_with_derivative")(v);
        },
        doc("parameter_with_derivative"));
    c.def_prop_ro(
        "parameter_name",
        nb::overload_cast<>(&AveragedImageGroundConnection::parameter_name,
                            nb::const_),
        doc("parameter_name"));
    c.def("_v_parameter_subset",
          nb::overload_cast<>(&AveragedImageGroundConnection::parameter_subset,
                              nb::const_));
    c.def(
        "_v_parameter_subset",
        [](AveragedImageGroundConnection& self,
           const blitz::Array<double, 1>& v) { self.parameter_subset(v); },
        "V"_a);
    c.def_prop_rw(
        "parameter_subset",
        [](nb::handle self) { return self.attr("_v_parameter_subset")(); },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_subset")(v);
        },
        doc("parameter_subset"));
    c.def("_v_parameter_with_derivative_subset",
          nb::overload_cast<>(
              &AveragedImageGroundConnection::parameter_with_derivative_subset,
              nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](AveragedImageGroundConnection& self, const ArrayAd<double, 1>& v) {
          self.parameter_with_derivative_subset(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_with_derivative_subset",
        [](nb::handle self) {
          return self.attr("_v_parameter_with_derivative_subset")();
        },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_with_derivative_subset")(v);
        },
        doc("parameter_with_derivative_subset"));
    c.def_prop_ro(
        "parameter_name_subset",
        nb::overload_cast<>(
            &AveragedImageGroundConnection::parameter_name_subset, nb::const_),
        doc("parameter_name_subset"));
    c.def_prop_ro(
        "parameter_mask",
        nb::overload_cast<>(&AveragedImageGroundConnection::parameter_mask,
                            nb::const_),
        doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // Overloads of a base class that the class's own declaration hides
    // (SWIG's python kept them).
    c.def("resolution_meter",
          nb::overload_cast<>(&AveragedImageGroundConnection::resolution_meter,
                              nb::const_),
          doc("resolution_meter"));
    // The python methods of ImageGroundConnection (a virtual base: not inherited).
    geocal_nb::igc_extras(c);
    cxx_python_rules_nb::register_type<AveragedImageGroundConnection>();
  }
}
