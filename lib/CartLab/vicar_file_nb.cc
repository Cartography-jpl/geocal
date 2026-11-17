// Python bindings for vicar_file.h, ecr.h, image_ground_connection.h (converted from vicar_file.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "vicar_file.h"
#include "ecr.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_vicar_file(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::VicarFile");
    nb::class_<VicarFile> c(m, "VicarFile", doc());
    // "enum": VicarFile also has a method label_type().
    nb::enum_<enum VicarFile::label_type>(c, "label_type", nb::is_arithmetic())
        .value("VICAR_INT", VicarFile::VICAR_INT)
        .value("VICAR_REAL", VicarFile::VICAR_REAL)
        .value("VICAR_STRING", VicarFile::VICAR_STRING)
        .export_values();
    nb::enum_<VicarFile::data_type>(c, "data_type", nb::is_arithmetic())
        .value("VICAR_BYTE", VicarFile::VICAR_BYTE)
        .value("VICAR_HALF", VicarFile::VICAR_HALF)
        .value("VICAR_FULL", VicarFile::VICAR_FULL)
        .value("VICAR_FLOAT", VicarFile::VICAR_FLOAT)
        .value("VICAR_DOUBLE", VicarFile::VICAR_DOUBLE)
        .export_values();
    nb::enum_<VicarFile::access_type>(c, "access_type", nb::is_arithmetic())
        .value("READ", VicarFile::READ)
        .value("WRITE", VicarFile::WRITE)
        .value("UPDATE", VicarFile::UPDATE)
        .export_values();
    nb::enum_<VicarFile::compression>(c, "compression", nb::is_arithmetic())
        .value("NONE", VicarFile::NONE)
        .value("BASIC", VicarFile::BASIC)
        .value("BASIC2", VicarFile::BASIC2)
        .export_values();
    nb::enum_<VicarFile::rsm_file_type>(c, "rsm_file_type", nb::is_arithmetic())
        .value("RSM_XML_FILE", VicarFile::RSM_XML_FILE)
        .value("RSM_NITF_FILE", VicarFile::RSM_NITF_FILE)
        .export_values();
    nb::enum_<VicarFile::glas_gfm_file_type>(c, "glas_gfm_file_type",
                                             nb::is_arithmetic())
        .value("GLAS_GFM_XML_FILE", VicarFile::GLAS_GFM_XML_FILE)
        .value("GLAS_GFM_NITF_FILE", VicarFile::GLAS_GFM_NITF_FILE)
        .export_values();
    c.def(nb::new_([](const std::string& Fname, VicarFile::access_type Access) {
            return std::make_shared<VicarFile>(Fname, Access);
          }),
          "Fname"_a, "Access"_a = VicarFile::READ);
    c.def(nb::new_([](const std::string& Fname, int Number_line,
                      int Number_sample, const std::string& Type) {
            return std::make_shared<VicarFile>(Fname, Number_line,
                                               Number_sample, Type);
          }),
          "Fname"_a, "Number_line"_a, "Number_sample"_a, "Type"_a = "BYTE");
    c.def(nb::new_([](const std::string& Fname, int Number_line,
                      int Number_sample, int Number_band,
                      const std::string& Type, const std::string& Org) {
            return std::make_shared<VicarFile>(
                Fname, Number_line, Number_sample, Number_band, Type, Org);
          }),
          "Fname"_a, "Number_line"_a, "Number_sample"_a, "Number_band"_a,
          "Type"_a = "BYTE", "Org"_a = "BSQ");
    c.def(nb::new_([](int Instance, VicarFile::access_type Access,
                      const std::string& Name) {
            return std::make_shared<VicarFile>(Instance, Access, Name);
          }),
          "Instance"_a, "Access"_a = VicarFile::READ, "Name"_a = "INP");
    c.def(nb::new_([](int Instance, int Number_line, int Number_sample,
                      int Number_band, const std::string& Type,
                      const std::string& Name, const std::string& Org,
                      VicarFile::compression C) {
            return std::make_shared<VicarFile>(Instance, Number_line,
                                               Number_sample, Number_band, Type,
                                               Name, Org, C);
          }),
          "Instance"_a, "Number_line"_a, "Number_sample"_a, "Number_band"_a = 1,
          "Type"_a = "BYTE", "Name"_a = "OUT", "Org"_a = "BSQ",
          "C"_a = VicarFile::NONE);
    c.def_static("vicar_available", &VicarFile::vicar_available,
                 doc("vicar_available"));
    c.def_static("is_vicar_file", &VicarFile::is_vicar_file, "Fname"_a,
                 doc("is_vicar_file"));
    c.def_static("file_name_to_unit", &VicarFile::file_name_to_unit, "Fname"_a,
                 doc("file_name_to_unit"));
    c.def("close", &VicarFile::close, doc("close"));
    c.def("flush", &VicarFile::flush, doc("flush"));
    c.def("label_delete", &VicarFile::label_delete, "F"_a, "Property"_a = "",
          doc("label_delete"));
    c.def("label_set",
          nb::overload_cast<const std::string&, int, const std::string&>(
              &VicarFile::label_set),
          "F"_a, "Val"_a, "Property"_a = "", doc("label_set"));
    c.def("label_set",
          nb::overload_cast<const std::string&, double, const std::string&>(
              &VicarFile::label_set),
          "F"_a, "Val"_a, "Property"_a = "", doc("label_set"));
    c.def("label_set",
          nb::overload_cast<const std::string&, const std::string&,
                            const std::string&>(&VicarFile::label_set),
          "F"_a, "Val"_a, "Property"_a = "", doc("label_set"));
    c.def_prop_ro("access", nb::overload_cast<>(&VicarFile::access, nb::const_),
                  doc("access"));
    c.def_prop_ro("force_area_pixel",
                  nb::overload_cast<>(&VicarFile::force_area_pixel, nb::const_),
                  doc("force_area_pixel"));
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(&VicarFile::file_name, nb::const_),
                  doc("file_name"));
    c.def_prop_ro("number_band",
                  nb::overload_cast<>(&VicarFile::number_band, nb::const_),
                  doc("number_band"));
    c.def_prop_ro("number_line",
                  nb::overload_cast<>(&VicarFile::number_line, nb::const_),
                  doc("number_line"));
    c.def_prop_ro("number_sample",
                  nb::overload_cast<>(&VicarFile::number_sample, nb::const_),
                  doc("number_sample"));
    c.def_prop_ro("type", nb::overload_cast<>(&VicarFile::type, nb::const_),
                  doc("type"));
    c.def_prop_ro("unit", nb::overload_cast<>(&VicarFile::unit, nb::const_),
                  doc("unit"));
    c.def_prop_rw(
        "map_info", nb::overload_cast<>(&VicarFile::map_info, nb::const_),
        [](VicarFile& self, const MapInfo& v) { self.map_info(v); },
        doc("map_info"));
    c.def_prop_rw(
        "rpc", nb::overload_cast<>(&VicarFile::rpc, nb::const_),
        [](VicarFile& self, const Rpc& v) { self.rpc(v); }, doc("rpc"));
    c.def_prop_rw(
        "rsm", nb::overload_cast<>(&VicarFile::rsm, nb::const_),
        [](VicarFile& self, const std::shared_ptr<Rsm>& v) { self.rsm(v); },
        doc("rsm"));
    c.def_prop_rw(
        "igc_glas_gfm",
        nb::overload_cast<>(&VicarFile::igc_glas_gfm, nb::const_),
        [](VicarFile& self, const std::shared_ptr<ImageGroundConnection>& v) {
          self.igc_glas_gfm(v);
        },
        doc("igc_glas_gfm"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // HAND CONVERT: %pythoncode
    //   def rsm_save_xml(self, value):
    //     self._v_rsm(value, self.RSM_XML_FILE)
    //
    // HAND CONVERT: %pythoncode
    //   def igc_glas_gfm_save_xml(self, value):
    //     self._v_igc_glas_gfm(value, self.GLAS_GFM_XML_FILE)
    //
    // HAND CONVERT: %extend  {
    //        int ltype(const std::string& N)
    //   	{return $self->label_type().find(N)->second;}
    //        std::vector<int> label_int(const std::string& N,
    //            const std::string& Prop = "")
    //   	{return $self->label<std::vector<int> >(N, Prop);}
    //        std::vector<float> label_float(const std::string& N,
    //           const std::string& Prop = "")
    //   	{return $self->label<std::vector<float> >(N, Prop);}
    //        std::vector<double> label_double(const std::string& N,
    //           const std::string& Prop = "")
    //   	{return $self->label<std::vector<double> >(N, Prop);}
    //        std::vector<std::string> label_string(const std::string& N,
    //           const std::string& Prop = "")
    //   	{return $self->label<std::vector<std::string> >(N, Prop);}
    //        std::vector<std::string> label_list()
    //        { std::vector<std::string> res;
    //          for(std::map<std::string, int>::const_iterator i =
    //              $self->label_type().begin();
    //              i != $self->label_type().end(); ++i)
    //           res.push_back((*i).first);
    //         return res;
    //        }
    //        std::vector<std::string> property_list() const
    //        { return std::vector<std::string>($self->property().begin(), $self->property().end());}
    //
    //     }
    // HAND CONVERT: %pythoncode
    //   def __getitem__(self, key):
    //       if(isinstance(key, list) or isinstance(key, tuple)):
    //         prop, ky = key
    //         tp = self.ltype(prop + " " + ky)
    //         if(tp == VicarFile.VICAR_INT):
    //            return self.label_int(ky, prop)
    //         elif(tp == VicarFile.VICAR_REAL):
    //            return self.label_double(ky, prop)
    //         else:
    //            return self.label_string(ky, prop)
    //       else:
    //         tp = self.ltype(key)
    //         if(tp == VicarFile.VICAR_INT):
    //            return self.label_int(key)
    //         elif(tp == VicarFile.VICAR_REAL):
    //            return self.label_double(key)
    //         else:
    //            return self.label_string(key)
    //
    //   def __setitem__(self, key, v):
    //       if(isinstance(key, list) or isinstance(key, tuple)):
    //         prop, ky = key
    //         self.label_set(ky, v, prop)
    //       else:
    //         self.label_set(key, v)
    //
    cxx_python_rules_nb::register_type<VicarFile>();
  }
}
