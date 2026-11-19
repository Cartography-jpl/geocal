// Python bindings for msp.h, the nanobind replacement for msp.i.
//
// This is a module of its own, msp_cxx, and not part of geocal_cxx: MSP is
// closed source and needs the old (gcc 4.8.5) C++ ABI, so msp.cc can't be
// linked into libgeocal. For the same reason this file includes nothing
// from geocal (the rules library's blitz array caster included): arrays go
// to and from numpy here, by copy, with plain nanobind.
#include "msp.h"
#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/vector.h>
#include <array>
#include <cstring>
#include <memory>
#include <vector>

namespace nb = nanobind;
using namespace nb::literals;

namespace {
// A numpy array (a copy, C order) of a blitz array of any layout.
template<class T, int N> nb::object to_numpy(const blitz::Array<T, N>& A)
{
  static_assert(N <= 2, "to_numpy only handles rank 1 and 2");
  std::array<size_t, N> shape;
  size_t n = 1;
  for(int i = 0; i < N; ++i) {
    shape[i] = A.extent(i);
    n *= shape[i];
  }
  std::unique_ptr<T[]> data(new T[n > 0 ? n : 1]);
  size_t k = 0;
  if constexpr(N == 1) {
    for(int i = 0; i < A.extent(0); ++i)
      data[k++] = A(A.lbound(0) + i);
  } else {
    for(int i = 0; i < A.extent(0); ++i)
      for(int j = 0; j < A.extent(1); ++j)
        data[k++] = A(A.lbound(0) + i, A.lbound(1) + j);
  }
  nb::capsule owner(data.get(),
                    [](void* p) noexcept { delete[] static_cast<T*>(p); });
  // The capsule owns the data now
  return nb::cast(
      nb::ndarray<nb::numpy, T>(data.release(), N, shape.data(), owner));
}

// A blitz array (a copy) from anything numpy can turn into doubles, e.g. a
// list.
blitz::Array<double, 1> array_1(nb::handle O)
{
  nb::object a =
      nb::module_::import_("numpy").attr("ascontiguousarray")(O, "float64");
  auto v = nb::cast<
      nb::ndarray<const double, nb::ndim<1>, nb::c_contig, nb::device::cpu>>(a);
  blitz::Array<double, 1> res(v.shape(0));
  for(int i = 0; i < static_cast<int>(v.shape(0)); ++i)
    res(i) = v.data()[i];
  return res;
}

blitz::Array<double, 2> array_2(nb::handle O)
{
  nb::object a =
      nb::module_::import_("numpy").attr("ascontiguousarray")(O, "float64");
  auto v = nb::cast<
      nb::ndarray<const double, nb::ndim<2>, nb::c_contig, nb::device::cpu>>(a);
  blitz::Array<double, 2> res(v.shape(0), v.shape(1));
  for(int i = 0; i < static_cast<int>(v.shape(0)); ++i)
    for(int j = 0; j < static_cast<int>(v.shape(1)); ++j)
      res(i, j) = v.data()[i * v.shape(1) + j];
  return res;
}
}

NB_MODULE(_msp_cxx, m)
{
  nb::class_<Msp>(m, "Msp", nb::dynamic_attr(), nb::is_weak_referenceable())
      .def(nb::init<const std::string&, int, const std::string&,
                    const std::string&>(),
           "Fname"_a, "Image_index"_a = 0, "Plugin_name"_a = "",
           "Model_name"_a = "")
      .def_static("msp_register_plugin", &Msp::msp_register_plugin,
                  "Plugin_name"_a)
      .def_static("msp_print_plugin_list", &Msp::msp_print_plugin_list)
      .def_static("msp_plugin_list", &Msp::msp_plugin_list)
      .def_static("msp_model_list", &Msp::msp_model_list, "Plugin"_a)
      .def_static("image_ids", &Msp::image_ids, "Fname"_a)
      .def("file_name", &Msp::file_name)
      .def("image_index", &Msp::image_index)
      .def("family", &Msp::family)
      .def("version", &Msp::version)
      .def("model_name", &Msp::model_name)
      .def("pedigree", &Msp::pedigree)
      .def("image_identifer", &Msp::image_identifer)
      .def("sensor_identifer", &Msp::sensor_identifer)
      .def("platform_identifer", &Msp::platform_identifer)
      .def("collection_identifer", &Msp::collection_identifer)
      .def("trajectory_identifer", &Msp::trajectory_identifer)
      .def("sensor_type", &Msp::sensor_type)
      .def("sensor_mode", &Msp::sensor_mode)
      .def("reference_date_time", &Msp::reference_date_time)
      .def(
          "sensor_velocity",
          [](Msp& self, double Line, double Sample) {
            return to_numpy(self.sensor_velocity(Line, Sample));
          },
          "Line"_a, "Sample"_a)
      .def(
          "image_coordinate",
          [](const Msp& self, nb::handle Gc_ecr) {
            return to_numpy(self.image_coordinate(array_1(Gc_ecr)));
          },
          "Gc_ecr"_a)
      .def(
          "cf_look_vector",
          [](const Msp& self, double Line, double Sample) {
            return to_numpy(self.cf_look_vector(Line, Sample));
          },
          "Line"_a, "Sample"_a)
      .def(
          "ground_coordinate_approx_height",
          [](const Msp& self, double Line, double Sample, double H) {
            return to_numpy(
                self.ground_coordinate_approx_height(Line, Sample, H));
          },
          "Line"_a, "Sample"_a, "H"_a)
      .def("image_size",
           [](const Msp& self) { return to_numpy(self.image_size()); })
      .def("pixel_time_base", &Msp::pixel_time_base, "Line"_a, "Sample"_a)
      .def("pixel_time_offset", &Msp::pixel_time_offset, "Line"_a, "Sample"_a)
      .def("covariance",
           [](const Msp& self) { return to_numpy(self.covariance()); })
      .def(
          "joint_covariance",
          [](const Msp& self, const Msp& igc2) {
            return to_numpy(self.joint_covariance(igc2));
          },
          "igc2"_a)
      .def(
          "ground_coordinate_with_cov",
          [](const Msp& self, double Line, double Sample, nb::handle Ic_cov,
             double H, double H_var) {
            return to_numpy(self.ground_coordinate_with_cov(
                Line, Sample, array_2(Ic_cov), H, H_var));
          },
          "Line"_a, "Sample"_a, "Ic_cov"_a, "H"_a, "H_var"_a)
      .def(
          "ce90_le90",
          [](const Msp& self, double Line, double Sample, double H) {
            return to_numpy(self.ce90_le90(Line, Sample, H));
          },
          "Line"_a, "Sample"_a, "H"_a)
      .def("generate_rsm_tre", &Msp::generate_rsm_tre, "Report"_a = "",
           "Rsm_config"_a = "");
}
