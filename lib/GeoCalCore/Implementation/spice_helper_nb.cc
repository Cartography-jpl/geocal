// Python bindings for auto_derivative.h, spice_helper.h, geocal_time.h, geocal_autoderivative_quaternion.h (converted from spice_helper.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "auto_derivative.h"
#include "spice_helper.h"
#include "geocal_time.h"
#include "geocal_autoderivative_quaternion.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_spice_helper(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SpiceHelper");
    nb::class_<SpiceHelper> c(m, "SpiceHelper", doc(), nb::dynamic_attr(),
                              nb::is_weak_referenceable());
    // SWIG's implicit default constructor (the .i declares none).
    c.def(nb::new_([]() { return std::make_shared<SpiceHelper>(); }));
    c.def_static("have_spice", &SpiceHelper::have_spice, doc("have_spice"));
    c.def_static("name_to_body", &SpiceHelper::name_to_body, "Name"_a,
                 doc("name_to_body"));
    c.def_static("body_name", &SpiceHelper::body_name, "Body_id"_a,
                 doc("body_name"));
    c.def_static("kernel_data_int", &SpiceHelper::kernel_data_int, "Dname"_a,
                 doc("kernel_data_int"));
    c.def_static("kernel_data_double", &SpiceHelper::kernel_data_double,
                 "Dname"_a, doc("kernel_data_double"));
    c.def_static("kernel_data_array_double",
                 &SpiceHelper::kernel_data_array_double, "Dname"_a,
                 doc("kernel_data_array_double"));
    c.def_static("latsrf", &SpiceHelper::latsrf, "Body_id"_a, "Tm"_a,
                 "Lat_deg"_a, "Lon_deg"_a, doc("latsrf"));
    c.def_static("fixed_frame_name", &SpiceHelper::fixed_frame_name,
                 "Body_id"_a, doc("fixed_frame_name"));
    c.def_static("spice_available", &SpiceHelper::spice_available,
                 doc("spice_available"));
    c.def_static("spice_setup", &SpiceHelper::spice_setup,
                 "Kernel"_a = "geocal.ker", "Force_kernel_pool_reset"_a = false,
                 doc("spice_setup"));
    c.def_static("add_kernel", &SpiceHelper::add_kernel, "Kernel"_a,
                 "Skip_save"_a = false, doc("add_kernel"));
    c.def_static("kernel_loaded", &SpiceHelper::kernel_loaded, "Kernel"_a,
                 doc("kernel_loaded"));
    c.def_static("conversion_quaternion", &SpiceHelper::conversion_quaternion,
                 "From"_a, "To"_a, "T"_a, doc("conversion_quaternion"));
    c.def_static(
        "state_vector",
        [](int Body_id, const std::string& Target_name, const Time& T,
           const std::string& Abcorr) {
          std::array<double, 3> out0{};
          std::array<double, 3> out1{};
          SpiceHelper::state_vector(Body_id, Target_name, T, out0, out1,
                                    Abcorr);
          return nb::make_tuple(out0, out1);
        },
        "Body_id"_a, "Target_name"_a, "T"_a, "Abcorr"_a = "NONE",
        doc("state_vector"));
    c.def_static("boresight_and_footprint",
                 &SpiceHelper::boresight_and_footprint, "T"_a, "Body_id"_a,
                 "Satellite_name"_a, "Camera_name"_a, "Corr_type"_a = "CN+S",
                 doc("boresight_and_footprint"));
    c.def_static(
        "surface_intersect",
        [](const Time& T, int Body_id, const std::string& Satellite_name,
           const std::string& Camera_name, const ScLookVector& Slv,
           const std::string& Corr_type, const std::string& Method) {
          std::shared_ptr<GroundCoordinate> out0{};
          double out1{};
          SpiceHelper::surface_intersect(T, Body_id, Satellite_name,
                                         Camera_name, Slv, out0, out1,
                                         Corr_type, Method);
          return nb::make_tuple(out0, out1);
        },
        "T"_a, "Body_id"_a, "Satellite_name"_a, "Camera_name"_a, "Slv"_a,
        "Corr_type"_a = "CN+S", "Method"_a = "Ellipsoid",
        doc("surface_intersect"));
    // Not a GenericObject: nothing to register.
  }
}
