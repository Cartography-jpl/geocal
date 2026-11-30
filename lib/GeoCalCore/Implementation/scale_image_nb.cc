// Python bindings for scale_image.h, image_ground_connection.h (converted from scale_image.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_nb_extras.h"
#include "scale_image.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_scale_image(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ScaleImage");
    nb::class_<ScaleImage, CalcRaster> c(m, "ScaleImage", doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Data,
                      double Scale_factor) {
            return std::make_shared<ScaleImage>(Data, Scale_factor);
          }),
          "Data"_a, "Scale_factor"_a);
    c.def_prop_ro("raw_data",
                  nb::overload_cast<>(&ScaleImage::raw_data, nb::const_),
                  doc("raw_data"));
    c.def_prop_ro("scale_factor",
                  nb::overload_cast<>(&ScaleImage::scale_factor, nb::const_),
                  doc("scale_factor"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ScaleImage>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ScaleImageMultiBand");
    nb::class_<ScaleImageMultiBand, CalcRasterMultiBand> c(
        m, "ScaleImageMultiBand", doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImageMultiBand>& Data,
                      double Scale_factor) {
            return std::make_shared<ScaleImageMultiBand>(Data, Scale_factor);
          }),
          "Data"_a, "Scale_factor"_a);
    c.def_prop_ro(
        "raw_data",
        nb::overload_cast<>(&ScaleImageMultiBand::raw_data, nb::const_),
        doc("raw_data"));
    c.def_prop_ro(
        "scale_factor",
        nb::overload_cast<>(&ScaleImageMultiBand::scale_factor, nb::const_),
        doc("scale_factor"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ScaleImageMultiBand>();
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): ImageGroundConnectionCopy; their methods are bound here.
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::ScaleImageGroundConnection");
    nb::class_<ScaleImageGroundConnection> c(m, "ScaleImageGroundConnection",
                                             doc(), nb::dynamic_attr(),
                                             nb::is_weak_referenceable());
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc,
                      double Scale_factor) {
            return std::make_shared<ScaleImageGroundConnection>(Igc,
                                                                Scale_factor);
          }),
          "Igc"_a, "Scale_factor"_a);
    c.def("ground_coordinate_dem",
          &ScaleImageGroundConnection::ground_coordinate_dem, "Ic"_a, "D"_a,
          doc("ground_coordinate_dem"));
    c.def("image_coordinate", &ScaleImageGroundConnection::image_coordinate,
          "Gc"_a, doc("image_coordinate"));
    c.def("cf_look_vector_lv", &ScaleImageGroundConnection::cf_look_vector_lv,
          "Ic"_a, doc("cf_look_vector_lv"));
    c.def("cf_look_vector_pos", &ScaleImageGroundConnection::cf_look_vector_pos,
          "Ic"_a, doc("cf_look_vector_pos"));
    c.def("collinearity_residual",
          &ScaleImageGroundConnection::collinearity_residual, "Gc"_a,
          "Ic_actual"_a, doc("collinearity_residual"));
    c.def("collinearity_residual_jacobian",
          &ScaleImageGroundConnection::collinearity_residual_jacobian, "Gc"_a,
          "Ic_actual"_a, doc("collinearity_residual_jacobian"));
    c.def(
        "compare_igc",
        [](const ScaleImageGroundConnection& self,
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
    c.def("ground_coordinate", &ScaleImageGroundConnection::ground_coordinate,
          "Ic"_a, doc("ground_coordinate"));
    c.def("ground_coordinate_approx_height",
          &ScaleImageGroundConnection::ground_coordinate_approx_height, "Ic"_a,
          "H"_a, doc("ground_coordinate_approx_height"));
    c.def(
        "image_coordinate_with_status",
        [](const ScaleImageGroundConnection& self, const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_with_status(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_with_status"));
    c.def(
        "image_coordinate_extended",
        [](const ScaleImageGroundConnection& self, const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_extended(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_extended"));
    c.def("image_coordinate_jac_cf",
          &ScaleImageGroundConnection::image_coordinate_jac_cf, "Gc"_a,
          doc("image_coordinate_jac_cf"));
    c.def("image_coordinate_jac_cf_fd",
          &ScaleImageGroundConnection::image_coordinate_jac_cf_fd, "Gc"_a,
          "Step_size"_a, doc("image_coordinate_jac_cf_fd"));
    c.def("image_coordinate_jac_parm",
          &ScaleImageGroundConnection::image_coordinate_jac_parm, "Gc"_a,
          doc("image_coordinate_jac_parm"));
    c.def("image_coordinate_jac_parm_fd",
          &ScaleImageGroundConnection::image_coordinate_jac_parm_fd, "Gc"_a,
          "Eps"_a, doc("image_coordinate_jac_parm_fd"));
    c.def("cover", &ScaleImageGroundConnection::cover, "Mi"_a, "boundary"_a = 0,
          doc("cover"));
    c.def("notify_change", &ScaleImageGroundConnection::notify_change,
          doc("notify_change"));
    c.def("pixel_time", &ScaleImageGroundConnection::pixel_time, "Ic"_a,
          doc("pixel_time"));
    c.def("resolution_meter",
          nb::overload_cast<const ImageCoordinate&>(
              &ScaleImageGroundConnection::resolution_meter, nb::const_),
          "Ic"_a, doc("resolution_meter"));
    c.def("footprint_resolution_line",
          &ScaleImageGroundConnection::footprint_resolution_line, "Line"_a,
          "Sample"_a, doc("footprint_resolution_line"));
    c.def("footprint_resolution_sample",
          &ScaleImageGroundConnection::footprint_resolution_sample, "Line"_a,
          "Sample"_a, doc("footprint_resolution_sample"));
    c.def("cf_look_vector_arr", &ScaleImageGroundConnection::cf_look_vector_arr,
          "ln_start"_a, "smp_start"_a, "nline"_a, "nsamp"_a,
          "nsubpixel_line"_a = 1, "nsubpixel_sample"_a = 1,
          "nintegration_step"_a = 1, doc("cf_look_vector_arr"));
    c.def("__dem",
          nb::overload_cast<const std::shared_ptr<Dem>&>(
              &ScaleImageGroundConnection::dem),
          "D"_a, doc("dem"));
    // dem: a settable property, as ImageGroundConnection's.
    c.def_prop_rw(
        "dem",
        [](const ScaleImageGroundConnection& self) { return self.dem_ptr(); },
        [](ScaleImageGroundConnection& self, const std::shared_ptr<Dem>& D) {
          self.dem(D);
        },
        doc("dem_ptr"));
    c.def("add_identity_gradient",
          &ScaleImageGroundConnection::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_ro("igc_original",
                  nb::overload_cast<>(&ScaleImageGroundConnection::igc_original,
                                      nb::const_),
                  doc("igc_original"));
    c.def_prop_ro(
        "naif_code",
        nb::overload_cast<>(&ScaleImageGroundConnection::naif_code, nb::const_),
        doc("naif_code"));
    c.def_prop_ro("cartesian_fixed",
                  nb::overload_cast<>(
                      &ScaleImageGroundConnection::cartesian_fixed, nb::const_),
                  doc("cartesian_fixed"));
    c.def_prop_rw(
        "image",
        nb::overload_cast<>(&ScaleImageGroundConnection::image, nb::const_),
        [](ScaleImageGroundConnection& self,
           const std::shared_ptr<RasterImage>& v) { self.image(v); },
        nb::for_setter(nb::arg("value").none()), doc("image"));
    c.def_prop_rw(
        "image_multi_band",
        nb::overload_cast<>(&ScaleImageGroundConnection::image_multi_band,
                            nb::const_),
        [](ScaleImageGroundConnection& self,
           const std::shared_ptr<RasterImageMultiBand>& v) {
          self.image_multi_band(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image_multi_band"));
    c.def_prop_rw(
        "image_mask",
        nb::overload_cast<>(&ScaleImageGroundConnection::image_mask,
                            nb::const_),
        [](ScaleImageGroundConnection& self,
           const std::shared_ptr<ImageMask>& v) { self.image_mask(v); },
        nb::for_setter(nb::arg("value").none()), doc("image_mask"));
    c.def_prop_rw(
        "ground_mask",
        nb::overload_cast<>(&ScaleImageGroundConnection::ground_mask,
                            nb::const_),
        [](ScaleImageGroundConnection& self,
           const std::shared_ptr<GroundMask>& v) { self.ground_mask(v); },
        nb::for_setter(nb::arg("value").none()), doc("ground_mask"));
    c.def_prop_ro("number_line",
                  nb::overload_cast<>(&ScaleImageGroundConnection::number_line,
                                      nb::const_),
                  doc("number_line"));
    c.def_prop_ro("number_sample",
                  nb::overload_cast<>(
                      &ScaleImageGroundConnection::number_sample, nb::const_),
                  doc("number_sample"));
    c.def_prop_ro("number_band",
                  nb::overload_cast<>(&ScaleImageGroundConnection::number_band,
                                      nb::const_),
                  doc("number_band"));
    c.def_prop_rw(
        "title",
        nb::overload_cast<>(&ScaleImageGroundConnection::title, nb::const_),
        [](ScaleImageGroundConnection& self, const std::string& v) {
          self.title(v);
        },
        doc("title"));
    c.def_prop_ro(
        "has_time",
        nb::overload_cast<>(&ScaleImageGroundConnection::has_time, nb::const_),
        doc("has_time"));
    c.def("_v_parameter",
          nb::overload_cast<>(&ScaleImageGroundConnection::parameter,
                              nb::const_));
    c.def(
        "_v_parameter",
        [](ScaleImageGroundConnection& self, const blitz::Array<double, 1>& v) {
          self.parameter(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          nb::overload_cast<>(
              &ScaleImageGroundConnection::parameter_with_derivative,
              nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](ScaleImageGroundConnection& self, const ArrayAd<double, 1>& v) {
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
    c.def_prop_ro("parameter_name",
                  nb::overload_cast<>(
                      &ScaleImageGroundConnection::parameter_name, nb::const_),
                  doc("parameter_name"));
    c.def("_v_parameter_subset",
          nb::overload_cast<>(&ScaleImageGroundConnection::parameter_subset,
                              nb::const_));
    c.def(
        "_v_parameter_subset",
        [](ScaleImageGroundConnection& self, const blitz::Array<double, 1>& v) {
          self.parameter_subset(v);
        },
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
              &ScaleImageGroundConnection::parameter_with_derivative_subset,
              nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](ScaleImageGroundConnection& self, const ArrayAd<double, 1>& v) {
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
        nb::overload_cast<>(&ScaleImageGroundConnection::parameter_name_subset,
                            nb::const_),
        doc("parameter_name_subset"));
    c.def_prop_ro("parameter_mask",
                  nb::overload_cast<>(
                      &ScaleImageGroundConnection::parameter_mask, nb::const_),
                  doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // Overloads of a base class that the class's own declaration hides
    // (SWIG's python kept them).
    c.def("resolution_meter",
          nb::overload_cast<>(&ScaleImageGroundConnection::resolution_meter,
                              nb::const_),
          doc("resolution_meter"));
    // The python methods of ImageGroundConnection (a virtual base: not inherited).
    geocal_nb::igc_extras(c);
    cxx_python_rules_nb::register_type<ScaleImageGroundConnection>();
  }
}
