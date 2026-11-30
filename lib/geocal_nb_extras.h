// Python methods the SWIG .i files added (%pythoncode) to a class that is a
// virtual base of others. nanobind can't make a virtual base the nanobind
// base of a derived class, so python doesn't inherit them: each derived
// class's binding calls the function too (geocal's binding files).
#pragma once
#include "geocal_nb_opaque.h"
#include "image_ground_connection.h"
#include "igc_collection.h"
#include <nanobind/stl/pair.h>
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
