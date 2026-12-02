// Python methods the SWIG .i files added (%pythoncode) to a class that is a
// virtual base of others. nanobind can't make a virtual base the nanobind
// base of a derived class, so python doesn't inherit them: each derived
// class's binding calls the function too (geocal's binding files).
#pragma once
#include "geocal_nb_opaque.h"
#include "image_ground_connection.h"
#include "igc_collection.h"
#include <nanobind/stl/pair.h>
#include <nanobind/stl/optional.h>
#include <optional>
#include <type_traits>

namespace geocal_nb {
namespace nb = nanobind;
using namespace nb::literals;

//-----------------------------------------------------------------------
/// Record the virtual base in the derived class (_cxx_bases, see
/// cxx_python_rules_nb::cxx_bases), so python code that adds a method to
/// the base can add it to the derived classes too
/// (geocal.binding_extension.add_to_virtual_base), and the stubs list it.
/// ImageGroundConnection and IgcCollection themselves record WithParameter
/// in their own binding.
//-----------------------------------------------------------------------

template<class C> void mark_virtual_base(C& c, const char* Base_name)
{
  if(!std::is_same_v<typename C::Type, GeoCal::ImageGroundConnection> &&
     !std::is_same_v<typename C::Type, GeoCal::IgcCollection>)
    cxx_python_rules_nb::cxx_bases(c, {Base_name});
}

//-----------------------------------------------------------------------
/// image_ground_connection.i's %pythoncode: cf_look_vector and
/// footprint_resolution return both values. (The settable dem property is
/// in each binding.)
//-----------------------------------------------------------------------

template<class C> void igc_extras(C& c)
{
  using T = C::Type;
  mark_virtual_base(c, "ImageGroundConnection");
  c.def(
      "cf_look_vector",
      [](const T& self, const GeoCal::ImageCoordinate& Ic) {
        return std::make_pair(self.cf_look_vector_lv(Ic),
                              self.cf_look_vector_pos(Ic));
      },
      "Ic"_a);
  c.def(
      "footprint_resolution",
      [](const T& self, int Line, int Sample) {
        return std::make_pair(self.footprint_resolution_line(Line, Sample),
                              self.footprint_resolution_sample(Line, Sample));
      },
      "Line"_a, "Sample"_a);
  // The GLAS/GFM ids (ImageGroundConnection::platform_id). Python code
  // used to set these as python attributes, so they keep those names.
  c.def_prop_rw(
      "platform_id",
      [](const T& self) { return self.ImageGroundConnection::platform_id(); },
      [](T& self, const std::string& V) {
        self.ImageGroundConnection::platform_id(V);
      },
      "Platform id of the image (CSEXRB TRE of a GLAS/GFM), empty if not "
      "known.");
  c.def_prop_rw(
      "payload_id",
      [](const T& self) { return self.ImageGroundConnection::payload_id(); },
      [](T& self, const std::string& V) {
        self.ImageGroundConnection::payload_id(V);
      },
      "Payload id of the image (CSEXRB TRE of a GLAS/GFM), empty if not "
      "known.");
  c.def_prop_rw(
      "sensor_id",
      [](const T& self) { return self.ImageGroundConnection::sensor_id(); },
      [](T& self, const std::string& V) {
        self.ImageGroundConnection::sensor_id(V);
      },
      "Sensor id of the image (CSEXRB TRE of a GLAS/GFM), empty if not "
      "known.");
  // The GLAS/GFM dynamic range and covariance (P16 S26), python
  // attributes before, now saved with the object like the ids.
  c.def_prop_rw(
      "dynamic_range",
      [](const T& self) -> std::optional<int> {
        int v = self.ImageGroundConnection::dynamic_range();
        if(v < 0)
          return std::nullopt;
        return v;
      },
      [](T& self, std::optional<int> V) {
        self.ImageGroundConnection::dynamic_range(V ? *V : -1);
      },
      "Dynamic range of the image (CSEXRB TRE of a GLAS/GFM), None if not "
      "known.");
  c.def_prop_rw(
      "glas_gfm_covariance_des",
      [](const T& self) {
        return self.ImageGroundConnection::glas_gfm_covariance_des();
      },
      [](T& self, const std::string& V) {
        self.ImageGroundConnection::glas_gfm_covariance_des(V);
      },
      "The GLAS/GFM covariance as the data of its CSCSDB DES, empty if "
      "there is none (glas_gfm_covariance is the same as a "
      "GlasGfmCovariance).");
  c.def_prop_rw(
      "glas_gfm_covariance",
      [](const T& self) -> nb::object {
        const std::string& d =
            self.ImageGroundConnection::glas_gfm_covariance_des();
        if(d.empty())
          return nb::none();
        return nb::module_::import_("geocal.glas_gfm_covariance")
            .attr("_covariance_from_des_data")(nb::str(d.c_str(), d.size()));
      },
      [](T& self, nb::handle V) {
        if(V.is_none())
          self.ImageGroundConnection::glas_gfm_covariance_des("");
        else
          self.ImageGroundConnection::glas_gfm_covariance_des(
              nb::cast<std::string>(
                  nb::module_::import_("geocal.glas_gfm_covariance")
                      .attr("_covariance_to_des_data")(V)));
      },
      // typing.Any, not GlasGfmCovariance: a geocal name in a signature
      // makes nanobind's stubgen import geocal, whose python then adds
      // properties to the classes (GdalRasterImage's TRE ones) that it
      // writes into the stub as broken entries.
      nb::for_getter(nb::sig("def glas_gfm_covariance(self, /) -> typing.Any")),
      nb::for_setter("V"_a.none()),
      nb::for_setter(
          nb::sig("def glas_gfm_covariance(self, arg: typing.Any, /) -> None")),
      "GLAS/GFM covariance of the image (a GlasGfmCovariance), None if "
      "there is none. It is kept as its CSCSDB DES data "
      "(glas_gfm_covariance_des), so each read gives a new object: change "
      "it and set it back.");
}

//-----------------------------------------------------------------------
/// igc_collection.i's %pythoncode: ground_coordinate with an optional Dem
/// (the collection's own when None).
//-----------------------------------------------------------------------

template<class C> void igc_collection_extras(C& c)
{
  using T = C::Type;
  mark_virtual_base(c, "IgcCollection");
  c.def(
      "ground_coordinate",
      [](const T& self, int Image_index, const GeoCal::ImageCoordinate& Ic,
         const std::shared_ptr<GeoCal::Dem>& D) {
        if(D)
          return self.ground_coordinate_dem(Image_index, Ic, *D);
        return self.ground_coordinate(Image_index, Ic);
      },
      "image_index"_a, "ic"_a, "dem"_a.none() = nb::none());
}
}
