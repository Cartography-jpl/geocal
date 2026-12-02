// Python bindings for tie_point.h (converted from tie_point.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include <nanobind/make_iterator.h>
#include <algorithm>
#include "tie_point.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_tie_point(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::TiePoint");
    nb::class_<TiePoint> c(m, "TiePoint", doc(), nb::dynamic_attr(),
                           nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<TiePoint>(); }));
    c.def(nb::new_([](int Number_image) {
            return std::make_shared<TiePoint>(Number_image);
          }),
          "Number_image"_a);
    c.def(nb::new_([](const TiePoint& Tp) {
            return std::make_shared<TiePoint>(Tp);
          }),
          "Tp"_a);
    c.def("image_coordinate",
          nb::overload_cast<int>(&TiePoint::image_coordinate, nb::const_),
          "Image_index"_a, doc("image_coordinate"));
    c.def("image_coordinate",
          nb::overload_cast<int, const std::shared_ptr<ImageCoordinate>&,
                            double, double>(&TiePoint::image_coordinate),
          "Image_index"_a, "Ic"_a.none(), "Line_sigma"_a = 0.1,
          "Sample_sigma"_a = 0.1, doc("image_coordinate"));
    c.def("line_sigma", &TiePoint::line_sigma, "Image_index"_a,
          doc("line_sigma"));
    c.def("sample_sigma", &TiePoint::sample_sigma, "Image_index"_a,
          doc("sample_sigma"));
    c.def(
        "ic_pred",
        [](const TiePoint& self, const std::shared_ptr<IgcCollection>& Igccol)
            -> decltype(auto) { return self.ic_pred(*Igccol); },
        "Igccol"_a, doc("ic_pred"));
    c.def(
        "ic_diff",
        [](const TiePoint& self, const std::shared_ptr<IgcCollection>& Igccol)
            -> decltype(auto) { return self.ic_diff(*Igccol); },
        "Igccol"_a, doc("ic_diff"));
    c.def_prop_rw(
        "id", nb::overload_cast<>(&TiePoint::id, nb::const_),
        [](TiePoint& self, const int& v) { self.id(v); }, doc("id"));
    c.def_prop_rw(
        "is_gcp", nb::overload_cast<>(&TiePoint::is_gcp, nb::const_),
        [](TiePoint& self, const bool& v) { self.is_gcp(v); }, doc("is_gcp"));
    c.def_prop_rw(
        "ground_location",
        nb::overload_cast<>(&TiePoint::ground_location, nb::const_),
        [](TiePoint& self, const std::shared_ptr<GroundCoordinate>& v) {
          self.ground_location(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("ground_location"));
    c.def_prop_ro("number_image",
                  nb::overload_cast<>(&TiePoint::number_image, nb::const_),
                  doc("number_image"));
    c.def_prop_ro(
        "number_image_location",
        nb::overload_cast<>(&TiePoint::number_image_location, nb::const_),
        doc("number_image_location"));
    c.def_prop_ro("ic", nb::overload_cast<>(&TiePoint::ic, nb::const_),
                  doc("ic"));
    c.def_prop_ro("ic_sigma",
                  nb::overload_cast<>(&TiePoint::ic_sigma, nb::const_),
                  doc("ic_sigma"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<TiePoint>();
  }
  {
    auto c = cxx_python_rules_nb::unhashable(
        nb::bind_vector<std::vector<std::shared_ptr<TiePoint>>>(
            m, "TiePointVector", nb::dynamic_attr(),
            nb::is_weak_referenceable()));
    cxx_python_rules_nb::pickle_vector(c);
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): std::vector<std::shared_ptr<TiePoint>>; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs("GeoCal::TiePointCollection");
    nb::class_<TiePointCollection> c(m, "TiePointCollection", doc(),
                                     nb::dynamic_attr(),
                                     nb::is_weak_referenceable());
    // TiePointVector (std::vector) is a second C++ base, bound by bind_vector
    cxx_python_rules_nb::cxx_bases(c, {"TiePointVector"});
    c.def(nb::new_([]() { return std::make_shared<TiePointCollection>(); }));
    c.def(nb::new_([](const std::vector<std::shared_ptr<TiePoint>>& Tpv) {
            return std::make_shared<TiePointCollection>(Tpv);
          }),
          "Tpv"_a);
    c.def("add_ibis_file", &TiePointCollection::add_ibis_file, "Ibis_fname"_a,
          "New_image"_a, "D"_a.none(), doc("add_ibis_file"));
    c.def("data_array", &TiePointCollection::data_array, "Ref_image"_a.none(),
          doc("data_array"));
    c.def_prop_ro(
        "number_gcp",
        nb::overload_cast<>(&TiePointCollection::number_gcp, nb::const_),
        doc("number_gcp"));
    c.def_prop_ro("number_image_location",
                  &TiePointCollection::number_image_location,
                  doc("number_image_location"));
    // The python IgcCollection subclasses and the trampolines take the GIL
    // back themselves; they aren't thread safe, so they run serially.
    // IgcCollection is a virtual base of the collections, so it is taken
    // as a shared_ptr (the caster finds it), as in ic_pred.
    c.def(
        "collinearity_residual",
        [](const TiePointCollection& self,
           const std::shared_ptr<IgcCollection>& Igccol,
           const std::vector<std::shared_ptr<GroundCoordinate>>& Gl,
           int Number_task) {
          if(!Igccol)
            throw Exception("Igccol can't be None");
          return self.collinearity_residual(*Igccol, Gl, Number_task);
        },
        "Igccol"_a, "Ground_location"_a, "Number_task"_a = 1,
        nb::call_guard<nb::gil_scoped_release>(), doc("collinearity_residual"));
    c.def(
        "collinearity_residual_jacobian",
        [](const TiePointCollection& self,
           const std::shared_ptr<IgcCollection>& Igccol,
           const std::vector<std::shared_ptr<GroundCoordinate>>& Gl,
           int Number_task) {
          if(!Igccol)
            throw Exception("Igccol can't be None");
          return self.collinearity_residual_jacobian(*Igccol, Gl, Number_task);
        },
        "Igccol"_a, "Ground_location"_a, "Number_task"_a = 1,
        nb::call_guard<nb::gil_scoped_release>(),
        doc("collinearity_residual_jacobian"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // TiePointCollection is a std::vector of TiePoint pointers: the list
    // interface SWIG gave it through its std::vector base.
    using TPtr = std::shared_ptr<TiePoint>;
    auto wrap = [](const TiePointCollection& self, Py_ssize_t i) {
      auto n = static_cast<Py_ssize_t>(self.size());
      if(i < 0)
        i += n;
      if(i < 0 || i >= n)
        throw nb::index_error();
      return static_cast<std::size_t>(i);
    };
    c.def("__len__",
          [](const TiePointCollection& self) { return self.size(); });
    c.def("__getitem__", [wrap](const TiePointCollection& self, Py_ssize_t i) {
      return self[wrap(self, i)];
    });
    c.def("__getitem__",
          [](const TiePointCollection& self, const nb::slice& sl) {
            auto [start, stop, step, len] = sl.compute(self.size());
            std::vector<TPtr> res;
            res.reserve(len);
            for(std::size_t k = 0; k < len; ++k)
              res.push_back(self[static_cast<std::size_t>(
                  start + static_cast<Py_ssize_t>(k) * step)]);
            return res;
          });
    c.def("__setitem__", [wrap](TiePointCollection& self, Py_ssize_t i,
                                const TPtr& V) { self[wrap(self, i)] = V; });
    c.def("__delitem__", [wrap](TiePointCollection& self, Py_ssize_t i) {
      self.erase(self.begin() + static_cast<std::ptrdiff_t>(wrap(self, i)));
    });
    // By index, as a list's iterator: it sees items appended while it
    // runs, and never holds an iterator into a vector that has moved
    // (finding 116).
    // (nanobind's own bind_vector does the same.)
    c.def("__iter__", [](nb::handle_t<TiePointCollection> self) {
      return nb::detail::make_index_iterator<
          nb::rv_policy::automatic_reference_v, TiePointCollection>(
          nb::type<TiePointCollection>(), "TiePointIterator", self);
    });
    c.def(
        "append",
        [](TiePointCollection& self, const TPtr& V) { self.push_back(V); },
        "V"_a);
    c.def(
        "extend",
        [](TiePointCollection& self, const std::vector<TPtr>& V) {
          self.insert(self.end(), V.begin(), V.end());
        },
        "V"_a);
    c.def(
        "insert",
        [](TiePointCollection& self, Py_ssize_t i, const TPtr& V) {
          auto n = static_cast<Py_ssize_t>(self.size());
          if(i < 0)
            i = std::max<Py_ssize_t>(i + n, 0);
          i = std::min(i, n);
          self.insert(self.begin() + i, V);
        },
        "i"_a, "V"_a);
    c.def(
        "pop",
        [wrap](TiePointCollection& self, Py_ssize_t i) {
          auto k = wrap(self, i);
          TPtr res = self[k];
          self.erase(self.begin() + static_cast<std::ptrdiff_t>(k));
          return res;
        },
        "i"_a = -1);
    c.def("clear", [](TiePointCollection& self) { self.clear(); });
    c.def("size", [](const TiePointCollection& self) { return self.size(); });
    cxx_python_rules_nb::register_type<TiePointCollection>();
  }
}
