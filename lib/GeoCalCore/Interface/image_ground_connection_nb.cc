// Python bindings for image_ground_connection.h (converted from image_ground_connection.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_nb_extras.h"
#include <nanobind/stl/pair.h>
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

namespace {
// Reach the protected initialize (the usual "publicist": a member pointer
// taken through a derived class has the base class type).
struct IgcPublicist : ImageGroundConnection {
  using ImageGroundConnection::initialize;
};

class PyImageGroundConnection : public ImageGroundConnection {
public:
  NB_TRAMPOLINE(ImageGroundConnection);
  PyImageGroundConnection() : ImageGroundConnection() {}
  // By hand: the protected constructor, for python subclasses (the
  // converter leaves out protected members), and desc.
  PyImageGroundConnection(const std::shared_ptr<Dem>& D,
                          const std::shared_ptr<RasterImage>& Img,
                          const std::shared_ptr<RasterImageMultiBand>& Img_mb,
                          const std::string& Title,
                          const std::shared_ptr<ImageMask>& Img_mask,
                          const std::shared_ptr<GroundMask>& Ground_mask)
    : ImageGroundConnection(D, Img, Img_mb, Title, Img_mask, Ground_mask)
  {
  }
  std::string desc() const override { NB_OVERRIDE_NAME("desc", desc); }
  std::shared_ptr<CartesianFixedLookVector>
  cf_look_vector_lv(const ImageCoordinate& Ic) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("cf_look_vector_lv", cf_look_vector_lv,
                                     Ic);
  }
  std::shared_ptr<CartesianFixed>
  cf_look_vector_pos(const ImageCoordinate& Ic) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("cf_look_vector_pos", cf_look_vector_pos,
                                     Ic);
  }
  blitz::Array<double, 1>
  collinearity_residual(const GroundCoordinate& Gc,
                        const ImageCoordinate& Ic_actual) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("collinearity_residual",
                                      collinearity_residual, Gc, Ic_actual);
  }
  blitz::Array<double, 2> collinearity_residual_jacobian(
      const GroundCoordinate& Gc,
      const ImageCoordinate& Ic_actual) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("collinearity_residual_jacobian",
                                      collinearity_residual_jacobian, Gc,
                                      Ic_actual);
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate(const ImageCoordinate& Ic) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("ground_coordinate", ground_coordinate,
                                     Ic);
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_dem(const ImageCoordinate& Ic, const Dem& D) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_PURE_REFS("ground_coordinate_dem",
                                           ground_coordinate_dem, Ic, D);
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_approx_height(const ImageCoordinate& Ic,
                                  double H) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("ground_coordinate_approx_height",
                                      ground_coordinate_approx_height, Ic, H);
  }
  ImageCoordinate image_coordinate(const GroundCoordinate& Gc) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_PURE_REFS("image_coordinate", image_coordinate,
                                           Gc);
  }
  // By hand: the python form is f(gc) -> (ImageCoordinate, bool), not the
  // C++ output arguments (review pass 2, 3.6).
  void image_coordinate_with_status(const GroundCoordinate& Gc,
                                    ImageCoordinate& OUTPUT2,
                                    bool& OUTPUT) const override
  {
    constexpr uint64_t nb_hash =
        nanobind::detail::str_hash("image_coordinate_with_status");
    nanobind::detail::ticket nb_ticket(
        nb_trampoline, "image_coordinate_with_status", nb_hash, false);
    if(nb_ticket.key.is_valid()) {
      auto r = cxx_python_rules_nb::override_result<
          std::pair<ImageCoordinate, bool>>(
          cxx_python_rules_nb::call_override(
              nb_trampoline.base().attr(nb_ticket.key), Gc),
          "image_coordinate_with_status");
      OUTPUT2 = r.first;
      OUTPUT = r.second;
    } else
      NBBase::image_coordinate_with_status(Gc, OUTPUT2, OUTPUT);
  }
  // By hand: the python form is f(gc) -> (ImageCoordinate, bool), not the
  // C++ output arguments (review pass 2, 3.6).
  void image_coordinate_extended(const GroundCoordinate& Gc,
                                 ImageCoordinate& OUTPUT2,
                                 bool& OUTPUT) const override
  {
    constexpr uint64_t nb_hash =
        nanobind::detail::str_hash("image_coordinate_extended");
    nanobind::detail::ticket nb_ticket(
        nb_trampoline, "image_coordinate_extended", nb_hash, false);
    if(nb_ticket.key.is_valid()) {
      auto r = cxx_python_rules_nb::override_result<
          std::pair<ImageCoordinate, bool>>(
          cxx_python_rules_nb::call_override(
              nb_trampoline.base().attr(nb_ticket.key), Gc),
          "image_coordinate_extended");
      OUTPUT2 = r.first;
      OUTPUT = r.second;
    } else
      NBBase::image_coordinate_extended(Gc, OUTPUT2, OUTPUT);
  }
  blitz::Array<double, 2>
  image_coordinate_jac_cf(const CartesianFixed& Gc) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("image_coordinate_jac_cf",
                                     image_coordinate_jac_cf, Gc);
  }
  blitz::Array<double, 2>
  image_coordinate_jac_cf_fd(const CartesianFixed& Gc,
                             double Step_size) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("image_coordinate_jac_cf_fd",
                                      image_coordinate_jac_cf_fd, Gc,
                                      Step_size);
  }
  blitz::Array<double, 2>
  image_coordinate_jac_parm(const GroundCoordinate& Gc) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("image_coordinate_jac_parm",
                                     image_coordinate_jac_parm, Gc);
  }
  blitz::Array<double, 2>
  image_coordinate_jac_parm_fd(const GroundCoordinate& Gc,
                               const blitz::Array<double, 1>& Eps) override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("image_coordinate_jac_parm_fd",
                                      image_coordinate_jac_parm_fd, Gc, Eps);
  }
  Time pixel_time(const ImageCoordinate& Ic) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("pixel_time", pixel_time, Ic);
  }
  double resolution_meter(const ImageCoordinate& Ic) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("resolution_meter", resolution_meter, Ic);
  }
  double resolution_meter() const override
  {
    NB_OVERRIDE_NAME("resolution_meter", resolution_meter);
  }
  double footprint_resolution_line(int Line, int Sample) const override
  {
    NB_OVERRIDE_NAME("footprint_resolution_line", footprint_resolution_line,
                     Line, Sample);
  }
  double footprint_resolution_sample(int Line, int Sample) const override
  {
    NB_OVERRIDE_NAME("footprint_resolution_sample", footprint_resolution_sample,
                     Line, Sample);
  }
  blitz::Array<double, 7>
  cf_look_vector_arr(int ln_start, int smp_start, int nline, int nsamp,
                     int nsubpixel_line, int nsubpixel_sample,
                     int nintegration_step) const override
  {
    NB_OVERRIDE_NAME("cf_look_vector_arr", cf_look_vector_arr, ln_start,
                     smp_start, nline, nsamp, nsubpixel_line, nsubpixel_sample,
                     nintegration_step);
  }
  int number_line() const override
  {
    NB_OVERRIDE_NAME("_v_number_line", number_line);
  }
  int number_sample() const override
  {
    NB_OVERRIDE_NAME("_v_number_sample", number_sample);
  }
  int number_band() const override
  {
    NB_OVERRIDE_NAME("_v_number_band", number_band);
  }
  bool has_time() const override { NB_OVERRIDE_NAME("_v_has_time", has_time); }
  blitz::Array<double, 1> parameter() const override
  {
    NB_OVERRIDE_NAME("_v_parameter", parameter);
  }
  void parameter(const blitz::Array<double, 1>& V) override
  {
    NB_OVERRIDE_NAME("_v_parameter", parameter, V);
  }
  ArrayAd<double, 1> parameter_with_derivative() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_with_derivative", parameter_with_derivative);
  }
  void parameter_with_derivative(const ArrayAd<double, 1>& V) override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("_v_parameter_with_derivative",
                                     parameter_with_derivative, V);
  }
  std::vector<std::string> parameter_name() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_name", parameter_name);
  }
  blitz::Array<double, 1> parameter_subset() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_subset", parameter_subset);
  }
  void parameter_subset(const blitz::Array<double, 1>& V) override
  {
    NB_OVERRIDE_NAME("_v_parameter_subset", parameter_subset, V);
  }
  ArrayAd<double, 1> parameter_with_derivative_subset() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_with_derivative_subset",
                     parameter_with_derivative_subset);
  }
  void parameter_with_derivative_subset(const ArrayAd<double, 1>& V) override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("_v_parameter_with_derivative_subset",
                                     parameter_with_derivative_subset, V);
  }
  std::vector<std::string> parameter_name_subset() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_name_subset", parameter_name_subset);
  }
  blitz::Array<bool, 1> parameter_mask() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_mask", parameter_mask);
  }
};
}

CXX_PYTHON_RULES_NB_DIRECTOR_SERIALIZATION(PyImageGroundConnection,
                                           ImageGroundConnection,
                                           ImageGroundConnection)

void init_image_ground_connection(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::ImageGroundConnectionFailed");
    nb::class_<ImageGroundConnectionFailed, Exception> c(
        m, "ImageGroundConnectionFailed", doc());
    c.def(nb::new_([](const std::string& W) {
            return std::make_shared<ImageGroundConnectionFailed>(W);
          }),
          "W"_a);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<ImageGroundConnectionFailed>();
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): WithParameter; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ImageGroundConnection");
    nb::class_<ImageGroundConnection, PyImageGroundConnection> c(
        m, "ImageGroundConnection", doc(), nb::dynamic_attr(),
        nb::is_weak_referenceable());
    cxx_python_rules_nb::cxx_bases(c, {"WithParameter"});
    // The names the trampoline overrides (a python subclass may define
    // them); without a binding nanobind's lookup fails.
    c.def("desc", [](const ImageGroundConnection& self) {
      if(dynamic_cast<const PyImageGroundConnection*>(&self))
        return self.ImageGroundConnection::desc();
      return self.desc();
    });
    c.def("_v_has_time",
          [](const ImageGroundConnection& self) { return self.has_time(); });
    c.def("_v_number_band",
          [](const ImageGroundConnection& self) { return self.number_band(); });
    c.def("_v_number_line",
          [](const ImageGroundConnection& self) { return self.number_line(); });
    c.def("_v_number_sample", [](const ImageGroundConnection& self) {
      return self.number_sample();
    });
    c.def("_v_parameter_mask", [](const ImageGroundConnection& self) {
      return self.parameter_mask();
    });
    c.def("_v_parameter_name", [](const ImageGroundConnection& self) {
      return self.parameter_name();
    });
    c.def("_v_parameter_name_subset", [](const ImageGroundConnection& self) {
      return self.parameter_name_subset();
    });

    // Abstract: only a python subclass can be constructed. The images and
    // masks may be None; the Dem may not (triage #67: under SWIG a bad
    // argument to initialize crashed).
    cxx_python_rules_nb::abstract_init<>(c);
    cxx_python_rules_nb::abstract_init<
        const std::shared_ptr<Dem>&, const std::shared_ptr<RasterImage>&,
        const std::shared_ptr<RasterImageMultiBand>&, const std::string&,
        const std::shared_ptr<ImageMask>&, const std::shared_ptr<GroundMask>&>(
        c, "d"_a, "Img"_a.none(), "Img_mb"_a.none(), "Title"_a,
        "Img_mask"_a.none() = nb::none(), "Ground_mask"_a.none() = nb::none());
    c.def(
        "initialize",
        [](ImageGroundConnection& self, const std::shared_ptr<Dem>& D,
           const std::shared_ptr<RasterImage>& Img,
           const std::shared_ptr<RasterImageMultiBand>& Img_mb,
           const std::string& Title, const std::shared_ptr<ImageMask>& Img_mask,
           const std::shared_ptr<GroundMask>& Ground_mask) {
          (self.*(&IgcPublicist::initialize))(D, Img, Img_mb, Title, Img_mask,
                                              Ground_mask);
        },
        "d"_a, "Img"_a.none(), "Img_mb"_a.none(), "Title"_a,
        "Img_mask"_a.none() = nb::none(), "Ground_mask"_a.none() = nb::none(),
        doc("initialize"));
    c.def(
        "cf_look_vector_lv",
        [](const ImageGroundConnection& self,
           const ImageCoordinate& Ic) -> decltype(auto) {
          if(dynamic_cast<const PyImageGroundConnection*>(&self))
            return self.ImageGroundConnection::cf_look_vector_lv(Ic);
          return self.cf_look_vector_lv(Ic);
        },
        "Ic"_a, doc("cf_look_vector_lv"));
    c.def(
        "cf_look_vector_pos",
        [](const ImageGroundConnection& self,
           const ImageCoordinate& Ic) -> decltype(auto) {
          if(dynamic_cast<const PyImageGroundConnection*>(&self))
            return self.ImageGroundConnection::cf_look_vector_pos(Ic);
          return self.cf_look_vector_pos(Ic);
        },
        "Ic"_a, doc("cf_look_vector_pos"));
    c.def(
        "collinearity_residual",
        [](const ImageGroundConnection& self, const GroundCoordinate& Gc,
           const ImageCoordinate& Ic_actual) -> decltype(auto) {
          if(dynamic_cast<const PyImageGroundConnection*>(&self))
            return self.ImageGroundConnection::collinearity_residual(Gc,
                                                                     Ic_actual);
          return self.collinearity_residual(Gc, Ic_actual);
        },
        "Gc"_a, "Ic_actual"_a, doc("collinearity_residual"));
    c.def(
        "collinearity_residual_jacobian",
        [](const ImageGroundConnection& self, const GroundCoordinate& Gc,
           const ImageCoordinate& Ic_actual) -> decltype(auto) {
          if(dynamic_cast<const PyImageGroundConnection*>(&self))
            return self.ImageGroundConnection::collinearity_residual_jacobian(
                Gc, Ic_actual);
          return self.collinearity_residual_jacobian(Gc, Ic_actual);
        },
        "Gc"_a, "Ic_actual"_a, doc("collinearity_residual_jacobian"));
    c.def(
        "compare_igc",
        [](const ImageGroundConnection& self,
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
    c.def(
        "ground_coordinate",
        [](const ImageGroundConnection& self,
           const ImageCoordinate& Ic) -> decltype(auto) {
          if(dynamic_cast<const PyImageGroundConnection*>(&self))
            return self.ImageGroundConnection::ground_coordinate(Ic);
          return self.ground_coordinate(Ic);
        },
        "Ic"_a, doc("ground_coordinate"));
    c.def("ground_coordinate_dem",
          nb::overload_cast<const ImageCoordinate&, const Dem&>(
              &ImageGroundConnection::ground_coordinate_dem, nb::const_),
          "Ic"_a, "D"_a, doc("ground_coordinate_dem"));
    c.def(
        "ground_coordinate_approx_height",
        [](const ImageGroundConnection& self, const ImageCoordinate& Ic,
           double H) -> decltype(auto) {
          if(dynamic_cast<const PyImageGroundConnection*>(&self))
            return self.ImageGroundConnection::ground_coordinate_approx_height(
                Ic, H);
          return self.ground_coordinate_approx_height(Ic, H);
        },
        "Ic"_a, "H"_a, doc("ground_coordinate_approx_height"));
    c.def("image_coordinate",
          nb::overload_cast<const GroundCoordinate&>(
              &ImageGroundConnection::image_coordinate, nb::const_),
          "Gc"_a, doc("image_coordinate"));
    c.def(
        "image_coordinate_with_status",
        [](const ImageGroundConnection& self, const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_with_status(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_with_status"));
    c.def(
        "image_coordinate_extended",
        [](const ImageGroundConnection& self, const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_extended(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_extended"));
    c.def(
        "image_coordinate_jac_cf",
        [](const ImageGroundConnection& self,
           const CartesianFixed& Gc) -> decltype(auto) {
          if(dynamic_cast<const PyImageGroundConnection*>(&self))
            return self.ImageGroundConnection::image_coordinate_jac_cf(Gc);
          return self.image_coordinate_jac_cf(Gc);
        },
        "Gc"_a, doc("image_coordinate_jac_cf"));
    c.def(
        "image_coordinate_jac_cf_fd",
        [](const ImageGroundConnection& self, const CartesianFixed& Gc,
           double Step_size) -> decltype(auto) {
          if(dynamic_cast<const PyImageGroundConnection*>(&self))
            return self.ImageGroundConnection::image_coordinate_jac_cf_fd(
                Gc, Step_size);
          return self.image_coordinate_jac_cf_fd(Gc, Step_size);
        },
        "Gc"_a, "Step_size"_a, doc("image_coordinate_jac_cf_fd"));
    c.def(
        "image_coordinate_jac_parm",
        [](const ImageGroundConnection& self,
           const GroundCoordinate& Gc) -> decltype(auto) {
          if(dynamic_cast<const PyImageGroundConnection*>(&self))
            return self.ImageGroundConnection::image_coordinate_jac_parm(Gc);
          return self.image_coordinate_jac_parm(Gc);
        },
        "Gc"_a, doc("image_coordinate_jac_parm"));
    c.def(
        "image_coordinate_jac_parm_fd",
        [](ImageGroundConnection& self, const GroundCoordinate& Gc,
           const blitz::Array<double, 1>& Eps) -> decltype(auto) {
          if(dynamic_cast<PyImageGroundConnection*>(&self))
            return self.ImageGroundConnection::image_coordinate_jac_parm_fd(
                Gc, Eps);
          return self.image_coordinate_jac_parm_fd(Gc, Eps);
        },
        "Gc"_a, "Eps"_a, doc("image_coordinate_jac_parm_fd"));
    c.def("cover", &ImageGroundConnection::cover, "Mi"_a, "boundary"_a = 0,
          doc("cover"));
    c.def("notify_change", &ImageGroundConnection::notify_change,
          doc("notify_change"));
    c.def(
        "pixel_time",
        [](const ImageGroundConnection& self,
           const ImageCoordinate& Ic) -> decltype(auto) {
          if(dynamic_cast<const PyImageGroundConnection*>(&self))
            return self.ImageGroundConnection::pixel_time(Ic);
          return self.pixel_time(Ic);
        },
        "Ic"_a, doc("pixel_time"));
    c.def(
        "resolution_meter",
        [](const ImageGroundConnection& self,
           const ImageCoordinate& Ic) -> decltype(auto) {
          if(dynamic_cast<const PyImageGroundConnection*>(&self))
            return self.ImageGroundConnection::resolution_meter(Ic);
          return self.resolution_meter(Ic);
        },
        "Ic"_a, doc("resolution_meter"));
    c.def(
        "resolution_meter",
        [](const ImageGroundConnection& self) -> decltype(auto) {
          if(dynamic_cast<const PyImageGroundConnection*>(&self))
            return self.ImageGroundConnection::resolution_meter();
          return self.resolution_meter();
        },
        doc("resolution_meter"));
    c.def(
        "footprint_resolution_line",
        [](const ImageGroundConnection& self, int Line,
           int Sample) -> decltype(auto) {
          if(dynamic_cast<const PyImageGroundConnection*>(&self))
            return self.ImageGroundConnection::footprint_resolution_line(
                Line, Sample);
          return self.footprint_resolution_line(Line, Sample);
        },
        "Line"_a, "Sample"_a, doc("footprint_resolution_line"));
    c.def(
        "footprint_resolution_sample",
        [](const ImageGroundConnection& self, int Line,
           int Sample) -> decltype(auto) {
          if(dynamic_cast<const PyImageGroundConnection*>(&self))
            return self.ImageGroundConnection::footprint_resolution_sample(
                Line, Sample);
          return self.footprint_resolution_sample(Line, Sample);
        },
        "Line"_a, "Sample"_a, doc("footprint_resolution_sample"));
    c.def(
        "cf_look_vector_arr",
        [](const ImageGroundConnection& self, int ln_start, int smp_start,
           int nline, int nsamp, int nsubpixel_line, int nsubpixel_sample,
           int nintegration_step) -> decltype(auto) {
          if(dynamic_cast<const PyImageGroundConnection*>(&self))
            return self.ImageGroundConnection::cf_look_vector_arr(
                ln_start, smp_start, nline, nsamp, nsubpixel_line,
                nsubpixel_sample, nintegration_step);
          return self.cf_look_vector_arr(ln_start, smp_start, nline, nsamp,
                                         nsubpixel_line, nsubpixel_sample,
                                         nintegration_step);
        },
        "ln_start"_a, "smp_start"_a, "nline"_a, "nsamp"_a,
        "nsubpixel_line"_a = 1, "nsubpixel_sample"_a = 1,
        "nintegration_step"_a = 1, doc("cf_look_vector_arr"));
    c.def("__dem",
          nb::overload_cast<const std::shared_ptr<Dem>&>(
              &ImageGroundConnection::dem),
          "D"_a, doc("dem"));
    c.def("add_identity_gradient",
          &ImageGroundConnection::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_ro(
        "naif_code",
        nb::overload_cast<>(&ImageGroundConnection::naif_code, nb::const_),
        doc("naif_code"));
    c.def_prop_ro("cartesian_fixed",
                  nb::overload_cast<>(&ImageGroundConnection::cartesian_fixed,
                                      nb::const_),
                  doc("cartesian_fixed"));
    c.def_prop_rw(
        "image", nb::overload_cast<>(&ImageGroundConnection::image, nb::const_),
        [](ImageGroundConnection& self, const std::shared_ptr<RasterImage>& v) {
          self.image(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image"));
    c.def_prop_rw(
        "image_multi_band",
        nb::overload_cast<>(&ImageGroundConnection::image_multi_band,
                            nb::const_),
        [](ImageGroundConnection& self,
           const std::shared_ptr<RasterImageMultiBand>& v) {
          self.image_multi_band(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image_multi_band"));
    c.def_prop_rw(
        "image_mask",
        nb::overload_cast<>(&ImageGroundConnection::image_mask, nb::const_),
        [](ImageGroundConnection& self, const std::shared_ptr<ImageMask>& v) {
          self.image_mask(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image_mask"));
    c.def_prop_rw(
        "ground_mask",
        nb::overload_cast<>(&ImageGroundConnection::ground_mask, nb::const_),
        [](ImageGroundConnection& self, const std::shared_ptr<GroundMask>& v) {
          self.ground_mask(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("ground_mask"));
    c.def_prop_ro(
        "number_line",
        nb::overload_cast<>(&ImageGroundConnection::number_line, nb::const_),
        doc("number_line"));
    c.def_prop_ro(
        "number_sample",
        nb::overload_cast<>(&ImageGroundConnection::number_sample, nb::const_),
        doc("number_sample"));
    c.def_prop_ro(
        "number_band",
        nb::overload_cast<>(&ImageGroundConnection::number_band, nb::const_),
        doc("number_band"));
    c.def_prop_rw(
        "title", nb::overload_cast<>(&ImageGroundConnection::title, nb::const_),
        [](ImageGroundConnection& self, const std::string& v) {
          self.title(v);
        },
        doc("title"));
    c.def_prop_ro(
        "has_time",
        nb::overload_cast<>(&ImageGroundConnection::has_time, nb::const_),
        doc("has_time"));
    c.def("_v_parameter",
          [](const ImageGroundConnection& self) -> decltype(auto) {
            if(dynamic_cast<const PyImageGroundConnection*>(&self))
              return self.ImageGroundConnection::parameter();
            return self.parameter();
          });
    c.def(
        "_v_parameter",
        [](ImageGroundConnection& self, const blitz::Array<double, 1>& v) {
          if(dynamic_cast<PyImageGroundConnection*>(&self))
            self.ImageGroundConnection::parameter(v);
          else
            self.parameter(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          [](const ImageGroundConnection& self) -> decltype(auto) {
            if(dynamic_cast<const PyImageGroundConnection*>(&self))
              return self.ImageGroundConnection::parameter_with_derivative();
            return self.parameter_with_derivative();
          });
    c.def(
        "_v_parameter_with_derivative",
        [](ImageGroundConnection& self, const ArrayAd<double, 1>& v) {
          if(dynamic_cast<PyImageGroundConnection*>(&self))
            self.ImageGroundConnection::parameter_with_derivative(v);
          else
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
        nb::overload_cast<>(&ImageGroundConnection::parameter_name, nb::const_),
        doc("parameter_name"));
    c.def("_v_parameter_subset",
          [](const ImageGroundConnection& self) -> decltype(auto) {
            if(dynamic_cast<const PyImageGroundConnection*>(&self))
              return self.ImageGroundConnection::parameter_subset();
            return self.parameter_subset();
          });
    c.def(
        "_v_parameter_subset",
        [](ImageGroundConnection& self, const blitz::Array<double, 1>& v) {
          if(dynamic_cast<PyImageGroundConnection*>(&self))
            self.ImageGroundConnection::parameter_subset(v);
          else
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
          [](const ImageGroundConnection& self) -> decltype(auto) {
            if(dynamic_cast<const PyImageGroundConnection*>(&self))
              return self
                  .ImageGroundConnection::parameter_with_derivative_subset();
            return self.parameter_with_derivative_subset();
          });
    c.def(
        "_v_parameter_with_derivative_subset",
        [](ImageGroundConnection& self, const ArrayAd<double, 1>& v) {
          if(dynamic_cast<PyImageGroundConnection*>(&self))
            self.ImageGroundConnection::parameter_with_derivative_subset(v);
          else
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
        nb::overload_cast<>(&ImageGroundConnection::parameter_name_subset,
                            nb::const_),
        doc("parameter_name_subset"));
    c.def_prop_ro(
        "parameter_mask",
        nb::overload_cast<>(&ImageGroundConnection::parameter_mask, nb::const_),
        doc("parameter_mask"));
    // Settable (image_ground_connection.i's %pythoncode setter).
    c.def_prop_rw(
        "dem", nb::overload_cast<>(&ImageGroundConnection::dem_ptr, nb::const_),
        [](ImageGroundConnection& self, const std::shared_ptr<Dem>& D) {
          self.dem(D);
        },
        doc("dem_ptr"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The rest of image_ground_connection.i's %pythoncode.
    geocal_nb::igc_extras(c);
    cxx_python_rules_nb::register_type<ImageGroundConnection>();
    cxx_python_rules_nb::register_alias<PyImageGroundConnection,
                                        ImageGroundConnection>();
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): ImageGroundConnection; their methods are bound here.
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::OffsetImageGroundConnection");
    nb::class_<OffsetImageGroundConnection> c(m, "OffsetImageGroundConnection",
                                              doc(), nb::dynamic_attr(),
                                              nb::is_weak_referenceable());
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Ig_original,
                      double Line_offset, double Sample_offset) {
            return std::make_shared<OffsetImageGroundConnection>(
                Ig_original, Line_offset, Sample_offset);
          }),
          "Ig_original"_a, "Line_offset"_a, "Sample_offset"_a);
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Ig_original,
                      int Lstart, int Sstart, int Number_line,
                      int Number_sample) {
            return std::make_shared<OffsetImageGroundConnection>(
                Ig_original, Lstart, Sstart, Number_line, Number_sample);
          }),
          "Ig_original"_a, "Lstart"_a, "Sstart"_a, "Number_line"_a,
          "Number_sample"_a);
    c.def("ground_coordinate_dem",
          &OffsetImageGroundConnection::ground_coordinate_dem, "Ic"_a, "D"_a,
          doc("ground_coordinate_dem"));
    c.def("image_coordinate", &OffsetImageGroundConnection::image_coordinate,
          "Gc"_a, doc("image_coordinate"));
    c.def("cf_look_vector_lv",
          nb::overload_cast<const ImageCoordinate&>(
              &OffsetImageGroundConnection::cf_look_vector_lv, nb::const_),
          "Ic"_a, doc("cf_look_vector_lv"));
    c.def("cf_look_vector_pos",
          nb::overload_cast<const ImageCoordinate&>(
              &OffsetImageGroundConnection::cf_look_vector_pos, nb::const_),
          "Ic"_a, doc("cf_look_vector_pos"));
    c.def("collinearity_residual",
          &OffsetImageGroundConnection::collinearity_residual, "Gc"_a,
          "Ic_actual"_a, doc("collinearity_residual"));
    c.def("collinearity_residual_jacobian",
          &OffsetImageGroundConnection::collinearity_residual_jacobian, "Gc"_a,
          "Ic_actual"_a, doc("collinearity_residual_jacobian"));
    c.def(
        "compare_igc",
        [](const OffsetImageGroundConnection& self,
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
    c.def("ground_coordinate", &OffsetImageGroundConnection::ground_coordinate,
          "Ic"_a, doc("ground_coordinate"));
    c.def("ground_coordinate_approx_height",
          &OffsetImageGroundConnection::ground_coordinate_approx_height, "Ic"_a,
          "H"_a, doc("ground_coordinate_approx_height"));
    c.def(
        "image_coordinate_with_status",
        [](const OffsetImageGroundConnection& self,
           const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_with_status(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_with_status"));
    c.def(
        "image_coordinate_extended",
        [](const OffsetImageGroundConnection& self,
           const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_extended(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_extended"));
    c.def("image_coordinate_jac_cf",
          &OffsetImageGroundConnection::image_coordinate_jac_cf, "Gc"_a,
          doc("image_coordinate_jac_cf"));
    c.def("image_coordinate_jac_cf_fd",
          &OffsetImageGroundConnection::image_coordinate_jac_cf_fd, "Gc"_a,
          "Step_size"_a, doc("image_coordinate_jac_cf_fd"));
    c.def("image_coordinate_jac_parm",
          &OffsetImageGroundConnection::image_coordinate_jac_parm, "Gc"_a,
          doc("image_coordinate_jac_parm"));
    c.def("image_coordinate_jac_parm_fd",
          &OffsetImageGroundConnection::image_coordinate_jac_parm_fd, "Gc"_a,
          "Eps"_a, doc("image_coordinate_jac_parm_fd"));
    c.def("cover", &OffsetImageGroundConnection::cover, "Mi"_a,
          "boundary"_a = 0, doc("cover"));
    c.def("notify_change", &OffsetImageGroundConnection::notify_change,
          doc("notify_change"));
    c.def("pixel_time", &OffsetImageGroundConnection::pixel_time, "Ic"_a,
          doc("pixel_time"));
    c.def("resolution_meter",
          nb::overload_cast<const ImageCoordinate&>(
              &OffsetImageGroundConnection::resolution_meter, nb::const_),
          "Ic"_a, doc("resolution_meter"));
    c.def("footprint_resolution_line",
          &OffsetImageGroundConnection::footprint_resolution_line, "Line"_a,
          "Sample"_a, doc("footprint_resolution_line"));
    c.def("footprint_resolution_sample",
          &OffsetImageGroundConnection::footprint_resolution_sample, "Line"_a,
          "Sample"_a, doc("footprint_resolution_sample"));
    c.def("cf_look_vector_arr",
          &OffsetImageGroundConnection::cf_look_vector_arr, "ln_start"_a,
          "smp_start"_a, "nline"_a, "nsamp"_a, "nsubpixel_line"_a = 1,
          "nsubpixel_sample"_a = 1, "nintegration_step"_a = 1,
          doc("cf_look_vector_arr"));
    c.def("__dem",
          nb::overload_cast<const std::shared_ptr<Dem>&>(
              &OffsetImageGroundConnection::dem),
          "D"_a, doc("dem"));
    // dem: a settable property, as ImageGroundConnection's.
    c.def_prop_rw(
        "dem",
        [](const OffsetImageGroundConnection& self) { return self.dem_ptr(); },
        [](OffsetImageGroundConnection& self, const std::shared_ptr<Dem>& D) {
          self.dem(D);
        },
        doc("dem_ptr"));
    c.def("add_identity_gradient",
          &OffsetImageGroundConnection::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_ro(
        "original_image_ground_connection",
        nb::overload_cast<>(
            &OffsetImageGroundConnection::original_image_ground_connection,
            nb::const_),
        doc("original_image_ground_connection"));
    c.def_prop_ro("line_offset",
                  nb::overload_cast<>(&OffsetImageGroundConnection::line_offset,
                                      nb::const_),
                  doc("line_offset"));
    c.def_prop_ro("sample_offset",
                  nb::overload_cast<>(
                      &OffsetImageGroundConnection::sample_offset, nb::const_),
                  doc("sample_offset"));
    c.def_prop_ro("naif_code",
                  nb::overload_cast<>(&OffsetImageGroundConnection::naif_code,
                                      nb::const_),
                  doc("naif_code"));
    c.def_prop_ro(
        "cartesian_fixed",
        nb::overload_cast<>(&OffsetImageGroundConnection::cartesian_fixed,
                            nb::const_),
        doc("cartesian_fixed"));
    c.def_prop_rw(
        "image",
        nb::overload_cast<>(&OffsetImageGroundConnection::image, nb::const_),
        [](OffsetImageGroundConnection& self,
           const std::shared_ptr<RasterImage>& v) { self.image(v); },
        nb::for_setter(nb::arg("value").none()), doc("image"));
    c.def_prop_rw(
        "image_multi_band",
        nb::overload_cast<>(&OffsetImageGroundConnection::image_multi_band,
                            nb::const_),
        [](OffsetImageGroundConnection& self,
           const std::shared_ptr<RasterImageMultiBand>& v) {
          self.image_multi_band(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image_multi_band"));
    c.def_prop_rw(
        "image_mask",
        nb::overload_cast<>(&OffsetImageGroundConnection::image_mask,
                            nb::const_),
        [](OffsetImageGroundConnection& self,
           const std::shared_ptr<ImageMask>& v) { self.image_mask(v); },
        nb::for_setter(nb::arg("value").none()), doc("image_mask"));
    c.def_prop_rw(
        "ground_mask",
        nb::overload_cast<>(&OffsetImageGroundConnection::ground_mask,
                            nb::const_),
        [](OffsetImageGroundConnection& self,
           const std::shared_ptr<GroundMask>& v) { self.ground_mask(v); },
        nb::for_setter(nb::arg("value").none()), doc("ground_mask"));
    c.def_prop_ro("number_line",
                  nb::overload_cast<>(&OffsetImageGroundConnection::number_line,
                                      nb::const_),
                  doc("number_line"));
    c.def_prop_ro("number_sample",
                  nb::overload_cast<>(
                      &OffsetImageGroundConnection::number_sample, nb::const_),
                  doc("number_sample"));
    c.def_prop_ro("number_band",
                  nb::overload_cast<>(&OffsetImageGroundConnection::number_band,
                                      nb::const_),
                  doc("number_band"));
    c.def_prop_rw(
        "title",
        nb::overload_cast<>(&OffsetImageGroundConnection::title, nb::const_),
        [](OffsetImageGroundConnection& self, const std::string& v) {
          self.title(v);
        },
        doc("title"));
    c.def_prop_ro(
        "has_time",
        nb::overload_cast<>(&OffsetImageGroundConnection::has_time, nb::const_),
        doc("has_time"));
    c.def("_v_parameter",
          nb::overload_cast<>(&OffsetImageGroundConnection::parameter,
                              nb::const_));
    c.def(
        "_v_parameter",
        [](OffsetImageGroundConnection& self,
           const blitz::Array<double, 1>& v) { self.parameter(v); },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          nb::overload_cast<>(
              &OffsetImageGroundConnection::parameter_with_derivative,
              nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](OffsetImageGroundConnection& self, const ArrayAd<double, 1>& v) {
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
                      &OffsetImageGroundConnection::parameter_name, nb::const_),
                  doc("parameter_name"));
    c.def("_v_parameter_subset",
          nb::overload_cast<>(&OffsetImageGroundConnection::parameter_subset,
                              nb::const_));
    c.def(
        "_v_parameter_subset",
        [](OffsetImageGroundConnection& self,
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
              &OffsetImageGroundConnection::parameter_with_derivative_subset,
              nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](OffsetImageGroundConnection& self, const ArrayAd<double, 1>& v) {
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
        nb::overload_cast<>(&OffsetImageGroundConnection::parameter_name_subset,
                            nb::const_),
        doc("parameter_name_subset"));
    c.def_prop_ro("parameter_mask",
                  nb::overload_cast<>(
                      &OffsetImageGroundConnection::parameter_mask, nb::const_),
                  doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // Overloads of a base class that the class's own declaration hides
    // (SWIG's python kept them).
    c.def("resolution_meter",
          nb::overload_cast<>(&OffsetImageGroundConnection::resolution_meter,
                              nb::const_),
          doc("resolution_meter"));
    // The python methods of ImageGroundConnection (a virtual base: not inherited).
    geocal_nb::igc_extras(c);
    cxx_python_rules_nb::register_type<OffsetImageGroundConnection>();
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): ImageGroundConnection; their methods are bound here.
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::ImageGroundConnectionCopy");
    nb::class_<ImageGroundConnectionCopy> c(m, "ImageGroundConnectionCopy",
                                            doc(), nb::dynamic_attr(),
                                            nb::is_weak_referenceable());
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc) {
            return std::make_shared<ImageGroundConnectionCopy>(Igc);
          }),
          "Igc"_a);
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc,
                      const std::shared_ptr<Dem>& d,
                      const std::shared_ptr<RasterImage>& Img,
                      const std::shared_ptr<RasterImageMultiBand>& Img_mb,
                      const std::string& Title,
                      const std::shared_ptr<ImageMask>& Img_mask,
                      const std::shared_ptr<GroundMask>& Ground_mask) {
            return std::make_shared<ImageGroundConnectionCopy>(
                Igc, d, Img, Img_mb, Title, Img_mask, Ground_mask);
          }),
          "Igc"_a, "d"_a, "Img"_a.none(), "Img_mb"_a.none(), "Title"_a,
          "Img_mask"_a.none(), "Ground_mask"_a.none());
    c.def("ground_coordinate_dem",
          &ImageGroundConnectionCopy::ground_coordinate_dem, "Ic"_a, "D"_a,
          doc("ground_coordinate_dem"));
    c.def("image_coordinate", &ImageGroundConnectionCopy::image_coordinate,
          "Gc"_a, doc("image_coordinate"));
    c.def("cf_look_vector_lv", &ImageGroundConnectionCopy::cf_look_vector_lv,
          "Ic"_a, doc("cf_look_vector_lv"));
    c.def("cf_look_vector_pos", &ImageGroundConnectionCopy::cf_look_vector_pos,
          "Ic"_a, doc("cf_look_vector_pos"));
    c.def("collinearity_residual",
          &ImageGroundConnectionCopy::collinearity_residual, "Gc"_a,
          "Ic_actual"_a, doc("collinearity_residual"));
    c.def("collinearity_residual_jacobian",
          &ImageGroundConnectionCopy::collinearity_residual_jacobian, "Gc"_a,
          "Ic_actual"_a, doc("collinearity_residual_jacobian"));
    c.def(
        "compare_igc",
        [](const ImageGroundConnectionCopy& self,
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
    c.def("ground_coordinate", &ImageGroundConnectionCopy::ground_coordinate,
          "Ic"_a, doc("ground_coordinate"));
    c.def("ground_coordinate_approx_height",
          &ImageGroundConnectionCopy::ground_coordinate_approx_height, "Ic"_a,
          "H"_a, doc("ground_coordinate_approx_height"));
    c.def(
        "image_coordinate_with_status",
        [](const ImageGroundConnectionCopy& self, const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_with_status(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_with_status"));
    c.def(
        "image_coordinate_extended",
        [](const ImageGroundConnectionCopy& self, const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_extended(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_extended"));
    c.def("image_coordinate_jac_cf",
          &ImageGroundConnectionCopy::image_coordinate_jac_cf, "Gc"_a,
          doc("image_coordinate_jac_cf"));
    c.def("image_coordinate_jac_cf_fd",
          &ImageGroundConnectionCopy::image_coordinate_jac_cf_fd, "Gc"_a,
          "Step_size"_a, doc("image_coordinate_jac_cf_fd"));
    c.def("image_coordinate_jac_parm",
          &ImageGroundConnectionCopy::image_coordinate_jac_parm, "Gc"_a,
          doc("image_coordinate_jac_parm"));
    c.def("image_coordinate_jac_parm_fd",
          &ImageGroundConnectionCopy::image_coordinate_jac_parm_fd, "Gc"_a,
          "Eps"_a, doc("image_coordinate_jac_parm_fd"));
    c.def("cover", &ImageGroundConnectionCopy::cover, "Mi"_a, "boundary"_a = 0,
          doc("cover"));
    c.def("notify_change", &ImageGroundConnectionCopy::notify_change,
          doc("notify_change"));
    c.def("pixel_time", &ImageGroundConnectionCopy::pixel_time, "Ic"_a,
          doc("pixel_time"));
    c.def("resolution_meter",
          nb::overload_cast<const ImageCoordinate&>(
              &ImageGroundConnectionCopy::resolution_meter, nb::const_),
          "Ic"_a, doc("resolution_meter"));
    c.def("footprint_resolution_line",
          &ImageGroundConnectionCopy::footprint_resolution_line, "Line"_a,
          "Sample"_a, doc("footprint_resolution_line"));
    c.def("footprint_resolution_sample",
          &ImageGroundConnectionCopy::footprint_resolution_sample, "Line"_a,
          "Sample"_a, doc("footprint_resolution_sample"));
    c.def("cf_look_vector_arr", &ImageGroundConnectionCopy::cf_look_vector_arr,
          "ln_start"_a, "smp_start"_a, "nline"_a, "nsamp"_a,
          "nsubpixel_line"_a = 1, "nsubpixel_sample"_a = 1,
          "nintegration_step"_a = 1, doc("cf_look_vector_arr"));
    c.def("__dem",
          nb::overload_cast<const std::shared_ptr<Dem>&>(
              &ImageGroundConnectionCopy::dem),
          "D"_a, doc("dem"));
    // dem: a settable property, as ImageGroundConnection's.
    c.def_prop_rw(
        "dem",
        [](const ImageGroundConnectionCopy& self) { return self.dem_ptr(); },
        [](ImageGroundConnectionCopy& self, const std::shared_ptr<Dem>& D) {
          self.dem(D);
        },
        doc("dem_ptr"));
    c.def("add_identity_gradient",
          &ImageGroundConnectionCopy::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_ro("igc_original",
                  nb::overload_cast<>(&ImageGroundConnectionCopy::igc_original,
                                      nb::const_),
                  doc("igc_original"));
    c.def_prop_ro(
        "naif_code",
        nb::overload_cast<>(&ImageGroundConnectionCopy::naif_code, nb::const_),
        doc("naif_code"));
    c.def_prop_ro("cartesian_fixed",
                  nb::overload_cast<>(
                      &ImageGroundConnectionCopy::cartesian_fixed, nb::const_),
                  doc("cartesian_fixed"));
    c.def_prop_rw(
        "image",
        nb::overload_cast<>(&ImageGroundConnectionCopy::image, nb::const_),
        [](ImageGroundConnectionCopy& self,
           const std::shared_ptr<RasterImage>& v) { self.image(v); },
        nb::for_setter(nb::arg("value").none()), doc("image"));
    c.def_prop_rw(
        "image_multi_band",
        nb::overload_cast<>(&ImageGroundConnectionCopy::image_multi_band,
                            nb::const_),
        [](ImageGroundConnectionCopy& self,
           const std::shared_ptr<RasterImageMultiBand>& v) {
          self.image_multi_band(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image_multi_band"));
    c.def_prop_rw(
        "image_mask",
        nb::overload_cast<>(&ImageGroundConnectionCopy::image_mask, nb::const_),
        [](ImageGroundConnectionCopy& self,
           const std::shared_ptr<ImageMask>& v) { self.image_mask(v); },
        nb::for_setter(nb::arg("value").none()), doc("image_mask"));
    c.def_prop_rw(
        "ground_mask",
        nb::overload_cast<>(&ImageGroundConnectionCopy::ground_mask,
                            nb::const_),
        [](ImageGroundConnectionCopy& self,
           const std::shared_ptr<GroundMask>& v) { self.ground_mask(v); },
        nb::for_setter(nb::arg("value").none()), doc("ground_mask"));
    c.def_prop_ro("number_line",
                  nb::overload_cast<>(&ImageGroundConnectionCopy::number_line,
                                      nb::const_),
                  doc("number_line"));
    c.def_prop_ro("number_sample",
                  nb::overload_cast<>(&ImageGroundConnectionCopy::number_sample,
                                      nb::const_),
                  doc("number_sample"));
    c.def_prop_ro("number_band",
                  nb::overload_cast<>(&ImageGroundConnectionCopy::number_band,
                                      nb::const_),
                  doc("number_band"));
    c.def_prop_rw(
        "title",
        nb::overload_cast<>(&ImageGroundConnectionCopy::title, nb::const_),
        [](ImageGroundConnectionCopy& self, const std::string& v) {
          self.title(v);
        },
        doc("title"));
    c.def_prop_ro(
        "has_time",
        nb::overload_cast<>(&ImageGroundConnectionCopy::has_time, nb::const_),
        doc("has_time"));
    c.def(
        "_v_parameter",
        nb::overload_cast<>(&ImageGroundConnectionCopy::parameter, nb::const_));
    c.def(
        "_v_parameter",
        [](ImageGroundConnectionCopy& self, const blitz::Array<double, 1>& v) {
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
            &ImageGroundConnectionCopy::parameter_with_derivative, nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](ImageGroundConnectionCopy& self, const ArrayAd<double, 1>& v) {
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
                      &ImageGroundConnectionCopy::parameter_name, nb::const_),
                  doc("parameter_name"));
    c.def("_v_parameter_subset",
          nb::overload_cast<>(&ImageGroundConnectionCopy::parameter_subset,
                              nb::const_));
    c.def(
        "_v_parameter_subset",
        [](ImageGroundConnectionCopy& self, const blitz::Array<double, 1>& v) {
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
              &ImageGroundConnectionCopy::parameter_with_derivative_subset,
              nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](ImageGroundConnectionCopy& self, const ArrayAd<double, 1>& v) {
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
        nb::overload_cast<>(&ImageGroundConnectionCopy::parameter_name_subset,
                            nb::const_),
        doc("parameter_name_subset"));
    c.def_prop_ro("parameter_mask",
                  nb::overload_cast<>(
                      &ImageGroundConnectionCopy::parameter_mask, nb::const_),
                  doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // Overloads of a base class that the class's own declaration hides
    // (SWIG's python kept them).
    c.def("resolution_meter",
          nb::overload_cast<>(&ImageGroundConnectionCopy::resolution_meter,
                              nb::const_),
          doc("resolution_meter"));
    // The python methods of ImageGroundConnection (a virtual base: not inherited).
    geocal_nb::igc_extras(c);
    cxx_python_rules_nb::register_type<ImageGroundConnectionCopy>();
  }
  {
    auto c = cxx_python_rules_nb::unhashable(
        nb::bind_vector<std::vector<std::shared_ptr<ImageGroundConnection>>>(
            m, "Vector_ImageGroundConnection", nb::dynamic_attr(),
            nb::is_weak_referenceable()));
    cxx_python_rules_nb::pickle_vector(c);
  }
}
