// Python bindings for igc_collection.h (converted from igc_collection.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_nb_extras.h"
#include "igc_collection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

namespace {
class PyIgcCollection : public IgcCollection {
public:
  NB_TRAMPOLINE(IgcCollection);
  PyIgcCollection() : IgcCollection() {}
  std::string desc() const override { NB_OVERRIDE_NAME("desc", desc); }
  blitz::Array<double, 1>
  collinearity_residual(int Image_index, const GroundCoordinate& Gc,
                        const ImageCoordinate& Ic_actual) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("collinearity_residual",
                                      collinearity_residual, Image_index, Gc,
                                      Ic_actual);
  }
  blitz::Array<double, 2> collinearity_residual_jacobian(
      int Image_index, const GroundCoordinate& Gc,
      const ImageCoordinate& Ic_actual) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("collinearity_residual_jacobian",
                                      collinearity_residual_jacobian,
                                      Image_index, Gc, Ic_actual);
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate(int Image_index, const ImageCoordinate& Ic) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("ground_coordinate", ground_coordinate,
                                      Image_index, Ic);
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_dem(int Image_index, const ImageCoordinate& Ic,
                        const Dem& D) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS(
        "ground_coordinate_dem", ground_coordinate_dem, Image_index, Ic, D);
  }
  std::shared_ptr<Dem> dem(int Image_index) const override
  {
    NB_OVERRIDE_NAME("dem", dem, Image_index);
  }
  ImageCoordinate image_coordinate(int Image_index,
                                   const GroundCoordinate& Gc) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("image_coordinate", image_coordinate,
                                      Image_index, Gc);
  }
  blitz::Array<double, 2>
  image_coordinate_jac_parm(int Image_index,
                            const CartesianFixed& Gc) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("image_coordinate_jac_parm",
                                      image_coordinate_jac_parm, Image_index,
                                      Gc);
  }
  blitz::Array<double, 2>
  image_coordinate_jac_parm_fd(int Image_index, const CartesianFixed& Gc,
                               const blitz::Array<double, 1>& Pstep) override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("image_coordinate_jac_parm_fd",
                                      image_coordinate_jac_parm_fd, Image_index,
                                      Gc, Pstep);
  }
  blitz::Array<double, 2>
  image_coordinate_jac_cf(int Image_index,
                          const CartesianFixed& Gc) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("image_coordinate_jac_cf",
                                      image_coordinate_jac_cf, Image_index, Gc);
  }
  blitz::Array<double, 2>
  image_coordinate_jac_cf_fd(int Image_index, const CartesianFixed& Gc,
                             double Step_size) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("image_coordinate_jac_cf_fd",
                                      image_coordinate_jac_cf_fd, Image_index,
                                      Gc, Step_size);
  }
  std::string title(int Image_index) const override
  {
    NB_OVERRIDE_NAME("title", title, Image_index);
  }
  std::shared_ptr<RasterImage> image(int Image_index) const override
  {
    NB_OVERRIDE_NAME("image", image, Image_index);
  }
  std::shared_ptr<ImageGroundConnection>
  image_ground_connection(int Image_index) const override
  {
    NB_OVERRIDE_PURE_NAME("image_ground_connection", image_ground_connection,
                          Image_index);
  }
  std::shared_ptr<IgcCollection>
  subset(const std::vector<int>& Index_set) const override
  {
    NB_OVERRIDE_PURE_NAME("subset", subset, Index_set);
  }
  int number_image() const override
  {
    NB_OVERRIDE_NAME("_v_number_image", number_image);
  }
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

CXX_PYTHON_RULES_NB_DIRECTOR_SERIALIZATION(PyIgcCollection, IgcCollection,
                                           IgcCollection)

void init_igc_collection(nb::module_& m)
{
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): WithParameter; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs("GeoCal::IgcCollection");
    nb::class_<IgcCollection, PyIgcCollection> c(m, "IgcCollection", doc(),
                                                 nb::dynamic_attr(),
                                                 nb::is_weak_referenceable());
    cxx_python_rules_nb::cxx_bases(c, {"WithParameter"});
    cxx_python_rules_nb::abstract_init<>(c);
    // The names the trampoline overrides (a python subclass may define
    // them); without a binding nanobind's lookup fails.
    c.def("_v_number_image",
          [](const IgcCollection& self) { return self.number_image(); });
    c.def("_v_parameter_mask",
          [](const IgcCollection& self) { return self.parameter_mask(); });
    c.def("_v_parameter_name",
          [](const IgcCollection& self) { return self.parameter_name(); });
    c.def("_v_parameter_name_subset", [](const IgcCollection& self) {
      return self.parameter_name_subset();
    });

    c.def(
        "desc",
        [](const IgcCollection& self) -> decltype(auto) {
          if(dynamic_cast<const PyIgcCollection*>(&self))
            return self.IgcCollection::desc();
          return self.desc();
        },
        doc("desc"));
    c.def(
        "collinearity_residual",
        [](const IgcCollection& self, int Image_index,
           const GroundCoordinate& Gc,
           const ImageCoordinate& Ic_actual) -> decltype(auto) {
          if(dynamic_cast<const PyIgcCollection*>(&self))
            return self.IgcCollection::collinearity_residual(Image_index, Gc,
                                                             Ic_actual);
          return self.collinearity_residual(Image_index, Gc, Ic_actual);
        },
        "Image_index"_a, "Gc"_a, "Ic_actual"_a, doc("collinearity_residual"));
    c.def(
        "collinearity_residual_jacobian",
        [](const IgcCollection& self, int Image_index,
           const GroundCoordinate& Gc,
           const ImageCoordinate& Ic_actual) -> decltype(auto) {
          if(dynamic_cast<const PyIgcCollection*>(&self))
            return self.IgcCollection::collinearity_residual_jacobian(
                Image_index, Gc, Ic_actual);
          return self.collinearity_residual_jacobian(Image_index, Gc,
                                                     Ic_actual);
        },
        "Image_index"_a, "Gc"_a, "Ic_actual"_a,
        doc("collinearity_residual_jacobian"));
    c.def(
        "__ground_coordinate",
        [](const IgcCollection& self, int Image_index,
           const ImageCoordinate& Ic) -> decltype(auto) {
          if(dynamic_cast<const PyIgcCollection*>(&self))
            return self.IgcCollection::ground_coordinate(Image_index, Ic);
          return self.ground_coordinate(Image_index, Ic);
        },
        "Image_index"_a, "Ic"_a, doc("ground_coordinate"));
    c.def(
        "ground_coordinate_dem",
        [](const IgcCollection& self, int Image_index,
           const ImageCoordinate& Ic, const Dem& D) -> decltype(auto) {
          if(dynamic_cast<const PyIgcCollection*>(&self))
            return self.IgcCollection::ground_coordinate_dem(Image_index, Ic,
                                                             D);
          return self.ground_coordinate_dem(Image_index, Ic, D);
        },
        "Image_index"_a, "Ic"_a, "D"_a, doc("ground_coordinate_dem"));
    c.def(
        "dem",
        [](const IgcCollection& self, int Image_index) -> decltype(auto) {
          if(dynamic_cast<const PyIgcCollection*>(&self))
            return self.IgcCollection::dem(Image_index);
          return self.dem(Image_index);
        },
        "Image_index"_a, doc("dem"));
    c.def(
        "image_coordinate",
        [](const IgcCollection& self, int Image_index,
           const GroundCoordinate& Gc) -> decltype(auto) {
          if(dynamic_cast<const PyIgcCollection*>(&self))
            return self.IgcCollection::image_coordinate(Image_index, Gc);
          return self.image_coordinate(Image_index, Gc);
        },
        "Image_index"_a, "Gc"_a, doc("image_coordinate"));
    c.def(
        "image_coordinate_jac_parm",
        [](const IgcCollection& self, int Image_index,
           const CartesianFixed& Gc) -> decltype(auto) {
          if(dynamic_cast<const PyIgcCollection*>(&self))
            return self.IgcCollection::image_coordinate_jac_parm(Image_index,
                                                                 Gc);
          return self.image_coordinate_jac_parm(Image_index, Gc);
        },
        "Image_index"_a, "Gc"_a, doc("image_coordinate_jac_parm"));
    c.def(
        "image_coordinate_jac_parm_fd",
        [](IgcCollection& self, int Image_index, const CartesianFixed& Gc,
           const blitz::Array<double, 1>& Pstep) -> decltype(auto) {
          if(dynamic_cast<PyIgcCollection*>(&self))
            return self.IgcCollection::image_coordinate_jac_parm_fd(Image_index,
                                                                    Gc, Pstep);
          return self.image_coordinate_jac_parm_fd(Image_index, Gc, Pstep);
        },
        "Image_index"_a, "Gc"_a, "Pstep"_a,
        doc("image_coordinate_jac_parm_fd"));
    c.def(
        "image_coordinate_jac_cf",
        [](const IgcCollection& self, int Image_index,
           const CartesianFixed& Gc) -> decltype(auto) {
          if(dynamic_cast<const PyIgcCollection*>(&self))
            return self.IgcCollection::image_coordinate_jac_cf(Image_index, Gc);
          return self.image_coordinate_jac_cf(Image_index, Gc);
        },
        "Image_index"_a, "Gc"_a, doc("image_coordinate_jac_cf"));
    c.def(
        "image_coordinate_jac_cf_fd",
        [](const IgcCollection& self, int Image_index, const CartesianFixed& Gc,
           double Step_size) -> decltype(auto) {
          if(dynamic_cast<const PyIgcCollection*>(&self))
            return self.IgcCollection::image_coordinate_jac_cf_fd(
                Image_index, Gc, Step_size);
          return self.image_coordinate_jac_cf_fd(Image_index, Gc, Step_size);
        },
        "Image_index"_a, "Gc"_a, "Step_size"_a,
        doc("image_coordinate_jac_cf_fd"));
    c.def(
        "title",
        [](const IgcCollection& self, int Image_index) -> decltype(auto) {
          if(dynamic_cast<const PyIgcCollection*>(&self))
            return self.IgcCollection::title(Image_index);
          return self.title(Image_index);
        },
        "Image_index"_a, doc("title"));
    c.def(
        "image",
        [](const IgcCollection& self, int Image_index) -> decltype(auto) {
          if(dynamic_cast<const PyIgcCollection*>(&self))
            return self.IgcCollection::image(Image_index);
          return self.image(Image_index);
        },
        "Image_index"_a, doc("image"));
    c.def("image_ground_connection",
          nb::overload_cast<int>(&IgcCollection::image_ground_connection,
                                 nb::const_),
          "Image_index"_a, doc("image_ground_connection"));
    c.def("subset", &IgcCollection::subset, "Index_set"_a, doc("subset"));
    c.def("add_identity_gradient", &IgcCollection::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_ro("number_image",
                  nb::overload_cast<>(&IgcCollection::number_image, nb::const_),
                  doc("number_image"));
    c.def("_v_parameter", [](const IgcCollection& self) -> decltype(auto) {
      if(dynamic_cast<const PyIgcCollection*>(&self))
        return self.IgcCollection::parameter();
      return self.parameter();
    });
    c.def(
        "_v_parameter",
        [](IgcCollection& self, const blitz::Array<double, 1>& v) {
          if(dynamic_cast<PyIgcCollection*>(&self))
            self.IgcCollection::parameter(v);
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
          [](const IgcCollection& self) -> decltype(auto) {
            if(dynamic_cast<const PyIgcCollection*>(&self))
              return self.IgcCollection::parameter_with_derivative();
            return self.parameter_with_derivative();
          });
    c.def(
        "_v_parameter_with_derivative",
        [](IgcCollection& self, const ArrayAd<double, 1>& v) {
          if(dynamic_cast<PyIgcCollection*>(&self))
            self.IgcCollection::parameter_with_derivative(v);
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
        nb::overload_cast<>(&IgcCollection::parameter_name, nb::const_),
        doc("parameter_name"));
    c.def("_v_parameter_subset",
          [](const IgcCollection& self) -> decltype(auto) {
            if(dynamic_cast<const PyIgcCollection*>(&self))
              return self.IgcCollection::parameter_subset();
            return self.parameter_subset();
          });
    c.def(
        "_v_parameter_subset",
        [](IgcCollection& self, const blitz::Array<double, 1>& v) {
          if(dynamic_cast<PyIgcCollection*>(&self))
            self.IgcCollection::parameter_subset(v);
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
          [](const IgcCollection& self) -> decltype(auto) {
            if(dynamic_cast<const PyIgcCollection*>(&self))
              return self.IgcCollection::parameter_with_derivative_subset();
            return self.parameter_with_derivative_subset();
          });
    c.def(
        "_v_parameter_with_derivative_subset",
        [](IgcCollection& self, const ArrayAd<double, 1>& v) {
          if(dynamic_cast<PyIgcCollection*>(&self))
            self.IgcCollection::parameter_with_derivative_subset(v);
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
        nb::overload_cast<>(&IgcCollection::parameter_name_subset, nb::const_),
        doc("parameter_name_subset"));
    c.def_prop_ro(
        "parameter_mask",
        nb::overload_cast<>(&IgcCollection::parameter_mask, nb::const_),
        doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // igc_collection.i's %pythoncode.
    geocal_nb::igc_collection_extras(c);
    cxx_python_rules_nb::register_type<IgcCollection>();
    cxx_python_rules_nb::register_alias<PyIgcCollection, IgcCollection>();
  }
}
