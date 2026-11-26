// Python bindings for archive_path.h. Python classes that save a file name
// in a pickle use it as the C++ classes do: resolve the name when the
// object is made, and pickle save_name().
#include "geocal_nb_opaque.h"
#include "archive_path.h"
#include <nanobind/stl/string.h>

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_archive_path(nb::module_& m)
{
  const auto doc = cxx_python_rules_nb::docs("GeoCal::ArchivePath");
  nb::class_<ArchivePath> c(m, "ArchivePath", doc(), nb::dynamic_attr(),
                            nb::is_weak_referenceable());
  // Not_path (python only) is ArchivePath.not_path, as a constructor
  // argument so that __reduce__ can name the class: pickle can't save a
  // nanobind function by name.
  c.def(
      "__init__",
      [](ArchivePath* Self, const std::string& Name, bool Always_path,
         bool Not_path) {
        new(Self) ArchivePath(Not_path ? ArchivePath::not_path(Name)
                                       : ArchivePath(Name, Always_path));
      },
      "Name"_a, "Always_path"_a = false, "Not_path"_a = false,
      doc("ArchivePath"));
  c.def_static("not_path", &ArchivePath::not_path, "Name"_a, doc("not_path"));
  c.def_prop_ro("written", &ArchivePath::written, doc("written"));
  c.def_prop_ro("resolved", &ArchivePath::resolved, doc("resolved"));
  c.def("save_name", &ArchivePath::save_name, doc("save_name"));
  c.def_prop_ro("description", &ArchivePath::description, doc("description"));
  c.def_prop_ro("empty", &ArchivePath::empty, doc("empty"));
  c.def("__str__", &ArchivePath::description);
  // Pickled as save_name(), so it is relative to the archive being written
  // (e.g. a python subclass's state in a .xml file) and resolved against
  // the archive being read.
  c.def("__reduce__", [](nb::handle Self) {
    const auto& p = nb::cast<const ArchivePath&>(Self);
    if(p.kind() == ArchivePath::Kind::NOT_PATH)
      return nb::make_tuple(Self.type(),
                            nb::make_tuple(p.written(), false, true));
    // A PATH stays a path (Always_path); a QUOTED_FILE is found again.
    return nb::make_tuple(
        Self.type(),
        nb::make_tuple(p.save_name(), p.kind() == ArchivePath::Kind::PATH));
  });
  c.def("__repr__", [](const ArchivePath& P) {
    return std::string("ArchivePath(") +
           nb::repr(nb::str(P.written().c_str())).c_str() + ")";
  });
}
