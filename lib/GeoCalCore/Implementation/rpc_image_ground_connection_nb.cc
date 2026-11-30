// Python bindings for rpc_image_ground_connection.h (converted from rpc_image_ground_connection.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_nb_extras.h"
#include "rpc_image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rpc_image_ground_connection(nb::module_& m)
{
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): ImageGroundConnection; their methods are bound here.
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::RpcImageGroundConnection");
    nb::class_<RpcImageGroundConnection> c(m, "RpcImageGroundConnection", doc(),
                                           nb::dynamic_attr(),
                                           nb::is_weak_referenceable());
    // A python class derives from RpcImageGroundConnection with an __init__ of its own
    // (geocal's python): constructed in __init__, not nb::new_.
    c.def(
        "__init__",
        [](RpcImageGroundConnection* self, const Rpc& R,
           const std::shared_ptr<Dem>& D,
           const std::shared_ptr<RasterImage>& Img, const std::string& Title) {
          new(self) RpcImageGroundConnection(R, D, Img, Title);
        },
        "R"_a, "D"_a, "Img"_a.none(), "Title"_a = "Image");
    c.def(
        "__init__",
        [](RpcImageGroundConnection* self, const Rpc& R,
           const std::shared_ptr<Dem>& D,
           const std::shared_ptr<RasterImage>& Img, const std::string& Title,
           const std::shared_ptr<ImageMask>& Img_mask) {
          new(self) RpcImageGroundConnection(R, D, Img, Title, Img_mask);
        },
        "R"_a, "D"_a, "Img"_a.none(), "Title"_a, "Img_mask"_a.none());
    c.def(
        "__init__",
        [](RpcImageGroundConnection* self, const Rpc& R,
           const std::shared_ptr<Dem>& D,
           const std::shared_ptr<RasterImage>& Img, const std::string& Title,
           const std::shared_ptr<ImageMask>& Img_mask,
           const std::shared_ptr<GroundMask>& Ground_mask,
           bool Fit_height_offset) {
          new(self) RpcImageGroundConnection(R, D, Img, Title, Img_mask,
                                             Ground_mask, Fit_height_offset);
        },
        "R"_a, "D"_a, "Img"_a.none(), "Title"_a, "Img_mask"_a.none(),
        "Ground_mask"_a.none(), "Fit_height_offset"_a = false);
    c.def(
        "__init__",
        [](RpcImageGroundConnection* self, const Rpc& R,
           const std::shared_ptr<Dem>& D,
           const std::shared_ptr<RasterImageMultiBand>& Img_mb,
           const std::string& Title) {
          new(self) RpcImageGroundConnection(R, D, Img_mb, Title);
        },
        "R"_a, "D"_a, "Img_mb"_a.none(), "Title"_a = "Image");
    c.def(
        "__init__",
        [](RpcImageGroundConnection* self, const Rpc& R,
           const std::shared_ptr<Dem>& D,
           const std::shared_ptr<RasterImageMultiBand>& Img_mb,
           const std::string& Title,
           const std::shared_ptr<ImageMask>& Img_mask) {
          new(self) RpcImageGroundConnection(R, D, Img_mb, Title, Img_mask);
        },
        "R"_a, "D"_a, "Img_mb"_a.none(), "Title"_a, "Img_mask"_a.none());
    c.def(
        "__init__",
        [](RpcImageGroundConnection* self, const Rpc& R,
           const std::shared_ptr<Dem>& D,
           const std::shared_ptr<RasterImageMultiBand>& Img_mb,
           const std::string& Title, const std::shared_ptr<ImageMask>& Img_mask,
           const std::shared_ptr<GroundMask>& Ground_mask,
           bool Fit_height_offset) {
          new(self) RpcImageGroundConnection(R, D, Img_mb, Title, Img_mask,
                                             Ground_mask, Fit_height_offset);
        },
        "R"_a, "D"_a, "Img_mb"_a.none(), "Title"_a, "Img_mask"_a.none(),
        "Ground_mask"_a.none(), "Fit_height_offset"_a = false);
    c.def(
        "__init__",
        [](RpcImageGroundConnection* self, const Rpc& R,
           const std::shared_ptr<Dem>& D,
           const std::shared_ptr<RasterImage>& Img,
           const std::shared_ptr<RasterImageMultiBand>& Img_mb,
           const std::string& Title) {
          new(self) RpcImageGroundConnection(R, D, Img, Img_mb, Title);
        },
        "R"_a, "D"_a, "Img"_a.none(), "Img_mb"_a.none(), "Title"_a = "Image");
    c.def(
        "__init__",
        [](RpcImageGroundConnection* self, const Rpc& R,
           const std::shared_ptr<Dem>& D,
           const std::shared_ptr<RasterImage>& Img,
           const std::shared_ptr<RasterImageMultiBand>& Img_mb,
           const std::string& Title,
           const std::shared_ptr<ImageMask>& Img_mask) {
          new(self)
              RpcImageGroundConnection(R, D, Img, Img_mb, Title, Img_mask);
        },
        "R"_a, "D"_a, "Img"_a.none(), "Img_mb"_a.none(), "Title"_a,
        "Img_mask"_a.none());
    c.def(
        "__init__",
        [](RpcImageGroundConnection* self, const Rpc& R,
           const std::shared_ptr<Dem>& D,
           const std::shared_ptr<RasterImage>& Img,
           const std::shared_ptr<RasterImageMultiBand>& Img_mb,
           const std::string& Title, const std::shared_ptr<ImageMask>& Img_mask,
           const std::shared_ptr<GroundMask>& Ground_mask,
           bool Fit_height_offset) {
          new(self) RpcImageGroundConnection(R, D, Img, Img_mb, Title, Img_mask,
                                             Ground_mask, Fit_height_offset);
        },
        "R"_a, "D"_a, "Img"_a.none(), "Img_mb"_a.none(), "Title"_a,
        "Img_mask"_a.none(), "Ground_mask"_a.none(),
        "Fit_height_offset"_a = false);
    c.def(
        "cf_look_vector",
        [](const RpcImageGroundConnection& self, const ImageCoordinate& Ic) {
          CartesianFixedLookVector out0{};
          std::shared_ptr<CartesianFixed> out1{};
          self.cf_look_vector(Ic, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Ic"_a, doc("cf_look_vector"));
    c.def("ground_coordinate_dem",
          &RpcImageGroundConnection::ground_coordinate_dem, "Ic"_a, "D"_a,
          doc("ground_coordinate_dem"));
    c.def("image_coordinate", &RpcImageGroundConnection::image_coordinate,
          "Gc"_a, doc("image_coordinate"));
    c.def("cf_look_vector_lv",
          nb::overload_cast<const ImageCoordinate&>(
              &RpcImageGroundConnection::cf_look_vector_lv, nb::const_),
          "Ic"_a, doc("cf_look_vector_lv"));
    c.def("cf_look_vector_pos",
          nb::overload_cast<const ImageCoordinate&>(
              &RpcImageGroundConnection::cf_look_vector_pos, nb::const_),
          "Ic"_a, doc("cf_look_vector_pos"));
    c.def("collinearity_residual",
          &RpcImageGroundConnection::collinearity_residual, "Gc"_a,
          "Ic_actual"_a, doc("collinearity_residual"));
    c.def("collinearity_residual_jacobian",
          &RpcImageGroundConnection::collinearity_residual_jacobian, "Gc"_a,
          "Ic_actual"_a, doc("collinearity_residual_jacobian"));
    c.def(
        "compare_igc",
        [](const RpcImageGroundConnection& self,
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
    c.def("ground_coordinate", &RpcImageGroundConnection::ground_coordinate,
          "Ic"_a, doc("ground_coordinate"));
    c.def("ground_coordinate_approx_height",
          &RpcImageGroundConnection::ground_coordinate_approx_height, "Ic"_a,
          "H"_a, doc("ground_coordinate_approx_height"));
    c.def(
        "image_coordinate_with_status",
        [](const RpcImageGroundConnection& self, const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_with_status(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_with_status"));
    c.def(
        "image_coordinate_extended",
        [](const RpcImageGroundConnection& self, const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_extended(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_extended"));
    c.def("image_coordinate_jac_cf",
          &RpcImageGroundConnection::image_coordinate_jac_cf, "Gc"_a,
          doc("image_coordinate_jac_cf"));
    c.def("image_coordinate_jac_cf_fd",
          &RpcImageGroundConnection::image_coordinate_jac_cf_fd, "Gc"_a,
          "Step_size"_a, doc("image_coordinate_jac_cf_fd"));
    c.def("image_coordinate_jac_parm",
          &RpcImageGroundConnection::image_coordinate_jac_parm, "Gc"_a,
          doc("image_coordinate_jac_parm"));
    c.def("image_coordinate_jac_parm_fd",
          &RpcImageGroundConnection::image_coordinate_jac_parm_fd, "Gc"_a,
          "Eps"_a, doc("image_coordinate_jac_parm_fd"));
    c.def("cover", &RpcImageGroundConnection::cover, "Mi"_a, "boundary"_a = 0,
          doc("cover"));
    c.def("notify_change", &RpcImageGroundConnection::notify_change,
          doc("notify_change"));
    c.def("pixel_time", &RpcImageGroundConnection::pixel_time, "Ic"_a,
          doc("pixel_time"));
    c.def("resolution_meter",
          nb::overload_cast<const ImageCoordinate&>(
              &RpcImageGroundConnection::resolution_meter, nb::const_),
          "Ic"_a, doc("resolution_meter"));
    c.def("footprint_resolution_line",
          &RpcImageGroundConnection::footprint_resolution_line, "Line"_a,
          "Sample"_a, doc("footprint_resolution_line"));
    c.def("footprint_resolution_sample",
          &RpcImageGroundConnection::footprint_resolution_sample, "Line"_a,
          "Sample"_a, doc("footprint_resolution_sample"));
    c.def("cf_look_vector_arr", &RpcImageGroundConnection::cf_look_vector_arr,
          "ln_start"_a, "smp_start"_a, "nline"_a, "nsamp"_a,
          "nsubpixel_line"_a = 1, "nsubpixel_sample"_a = 1,
          "nintegration_step"_a = 1, doc("cf_look_vector_arr"));
    c.def("__dem",
          nb::overload_cast<const std::shared_ptr<Dem>&>(
              &RpcImageGroundConnection::dem),
          "D"_a, doc("dem"));
    // dem: a settable property, as ImageGroundConnection's.
    c.def_prop_rw(
        "dem",
        [](const RpcImageGroundConnection& self) { return self.dem_ptr(); },
        [](RpcImageGroundConnection& self, const std::shared_ptr<Dem>& D) {
          self.dem(D);
        },
        doc("dem_ptr"));
    c.def("add_identity_gradient",
          &RpcImageGroundConnection::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_ro(
        "rpc",
        nb::overload_cast<>(&RpcImageGroundConnection::rpc_ptr, nb::const_),
        doc("rpc_ptr"));
    c.def_prop_rw(
        "fit_height_offset",
        nb::overload_cast<>(&RpcImageGroundConnection::fit_height_offset,
                            nb::const_),
        [](RpcImageGroundConnection& self, const bool& v) {
          self.fit_height_offset(v);
        },
        doc("fit_height_offset"));
    c.def_prop_ro(
        "naif_code",
        nb::overload_cast<>(&RpcImageGroundConnection::naif_code, nb::const_),
        doc("naif_code"));
    c.def_prop_ro("cartesian_fixed",
                  nb::overload_cast<>(
                      &RpcImageGroundConnection::cartesian_fixed, nb::const_),
                  doc("cartesian_fixed"));
    c.def_prop_rw(
        "image",
        nb::overload_cast<>(&RpcImageGroundConnection::image, nb::const_),
        [](RpcImageGroundConnection& self,
           const std::shared_ptr<RasterImage>& v) { self.image(v); },
        nb::for_setter(nb::arg("value").none()), doc("image"));
    c.def_prop_rw(
        "image_multi_band",
        nb::overload_cast<>(&RpcImageGroundConnection::image_multi_band,
                            nb::const_),
        [](RpcImageGroundConnection& self,
           const std::shared_ptr<RasterImageMultiBand>& v) {
          self.image_multi_band(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image_multi_band"));
    c.def_prop_rw(
        "image_mask",
        nb::overload_cast<>(&RpcImageGroundConnection::image_mask, nb::const_),
        [](RpcImageGroundConnection& self,
           const std::shared_ptr<ImageMask>& v) { self.image_mask(v); },
        nb::for_setter(nb::arg("value").none()), doc("image_mask"));
    c.def_prop_rw(
        "ground_mask",
        nb::overload_cast<>(&RpcImageGroundConnection::ground_mask, nb::const_),
        [](RpcImageGroundConnection& self,
           const std::shared_ptr<GroundMask>& v) { self.ground_mask(v); },
        nb::for_setter(nb::arg("value").none()), doc("ground_mask"));
    c.def_prop_ro(
        "number_line",
        nb::overload_cast<>(&RpcImageGroundConnection::number_line, nb::const_),
        doc("number_line"));
    c.def_prop_ro("number_sample",
                  nb::overload_cast<>(&RpcImageGroundConnection::number_sample,
                                      nb::const_),
                  doc("number_sample"));
    c.def_prop_ro(
        "number_band",
        nb::overload_cast<>(&RpcImageGroundConnection::number_band, nb::const_),
        doc("number_band"));
    c.def_prop_rw(
        "title",
        nb::overload_cast<>(&RpcImageGroundConnection::title, nb::const_),
        [](RpcImageGroundConnection& self, const std::string& v) {
          self.title(v);
        },
        doc("title"));
    c.def_prop_ro(
        "has_time",
        nb::overload_cast<>(&RpcImageGroundConnection::has_time, nb::const_),
        doc("has_time"));
    c.def(
        "_v_parameter",
        nb::overload_cast<>(&RpcImageGroundConnection::parameter, nb::const_));
    c.def(
        "_v_parameter",
        [](RpcImageGroundConnection& self, const blitz::Array<double, 1>& v) {
          self.parameter(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def(
        "_v_parameter_with_derivative",
        nb::overload_cast<>(
            &RpcImageGroundConnection::parameter_with_derivative, nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](RpcImageGroundConnection& self, const ArrayAd<double, 1>& v) {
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
                  nb::overload_cast<>(&RpcImageGroundConnection::parameter_name,
                                      nb::const_),
                  doc("parameter_name"));
    c.def("_v_parameter_subset",
          nb::overload_cast<>(&RpcImageGroundConnection::parameter_subset,
                              nb::const_));
    c.def(
        "_v_parameter_subset",
        [](RpcImageGroundConnection& self, const blitz::Array<double, 1>& v) {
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
              &RpcImageGroundConnection::parameter_with_derivative_subset,
              nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](RpcImageGroundConnection& self, const ArrayAd<double, 1>& v) {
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
        nb::overload_cast<>(&RpcImageGroundConnection::parameter_name_subset,
                            nb::const_),
        doc("parameter_name_subset"));
    c.def_prop_ro("parameter_mask",
                  nb::overload_cast<>(&RpcImageGroundConnection::parameter_mask,
                                      nb::const_),
                  doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // Overloads of a base class that the class's own declaration hides
    // (SWIG's python kept them).
    c.def("resolution_meter",
          nb::overload_cast<>(&RpcImageGroundConnection::resolution_meter,
                              nb::const_),
          doc("resolution_meter"));
    // The python methods of ImageGroundConnection (a virtual base: not inherited).
    geocal_nb::igc_extras(c);
    cxx_python_rules_nb::register_type<RpcImageGroundConnection>();
  }
}
