#pragma once
#include "global_fixture.h"
#include "serialize_function.h"
#include "generic_object.h"
#include <boost/test/unit_test.hpp>
#include <boost/test/tools/floating_point_comparison.hpp>
#include <boost/core/demangle.hpp>
#include <algorithm>
#include <locale>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>

//-----------------------------------------------------------------------
/// Check for two matrixes being equal
//-----------------------------------------------------------------------

#define BOOST_CHECK_MATRIX_CLOSE_TOL(A, B, tol)                                \
  BOOST_CHECK_LT(max(abs((A) - (B))), tol)
#define BOOST_CHECK_MATRIX_CLOSE(A, B) BOOST_CHECK_MATRIX_CLOSE_TOL(A, B, 1e-8)

//-----------------------------------------------------------------------
/// While it exists, the C++ global locale has a decimal comma and a
/// thousands separator ("1.000,5"), as an application that sets a German
/// locale with std::locale::global would have. Made from a facet, so it
/// needs no locale installed on the machine. New streams take it, so code
/// that formats or parses numbers in a stream it makes sees it.
//-----------------------------------------------------------------------

class GlobalDecimalCommaLocale {
public:
  GlobalDecimalCommaLocale()
    : old_(std::locale::global(std::locale(std::locale::classic(), new Punct)))
  {
  }
  GlobalDecimalCommaLocale(const GlobalDecimalCommaLocale&) = delete;
  GlobalDecimalCommaLocale& operator=(const GlobalDecimalCommaLocale&) = delete;
  ~GlobalDecimalCommaLocale() { std::locale::global(old_); }
private:
  struct Punct : std::numpunct<char> {
    char do_decimal_point() const override { return ','; }
    char do_thousands_sep() const override { return '.'; }
    std::string do_grouping() const override { return "\3"; }
  };
  std::locale old_;
};

//-----------------------------------------------------------------------
/// Check that Obj's thread_safety_members lists everything it holds:
/// every GenericObject that serializing Obj saves must be reached by
/// the thread safety walk (GenericObject::thread_safety). A member a
/// marked class forgets to list would otherwise never be checked. Saved
/// objects whose class name contains one of the strings in Not_listed
/// are allowed (members a class fills in lazily, which it doesn't list,
/// see GenericObject). Does nothing without serialization.
///
/// This checks Obj as it is: a null member is neither saved nor
/// reached, so give it an object with every optional member set.
//-----------------------------------------------------------------------

inline void
check_thread_safety_members(const std::shared_ptr<GeoCal::GenericObject>& Obj,
                            const std::vector<std::string>& Not_listed = {})
{
  if(!GeoCal::have_serialize_supported())
    return;
  const GeoCal::GenericObject& obj = *Obj;
  std::vector<GeoCal::SerializeObjectRecord::Entry> saved;
  {
    GeoCal::SerializeObjectRecord rec;
    (void)GeoCal::serialize_write_string(Obj);
    saved = rec.objects();
  }
  // Obj itself is always saved, so if it isn't recorded the check
  // itself isn't working.
  BOOST_CHECK(std::ranges::find(saved, Obj.get(),
                                &GeoCal::SerializeObjectRecord::Entry::obj) !=
              saved.end());
  std::vector<const GeoCal::GenericObject*> reached =
      GeoCal::thread_safety_reachable(*Obj);
  std::unordered_set<const GeoCal::GenericObject*> reached_set(reached.begin(),
                                                               reached.end());
  // Only the recorded class is used, never the saved pointer itself (an
  // object made and destroyed while saving would be gone).
  for(const auto& e : saved) {
    if(reached_set.contains(e.obj))
      continue;
    std::string name = boost::core::demangle(e.type->name());
    if(std::ranges::none_of(
           Not_listed, [&](const std::string& N) { return name.contains(N); }))
      BOOST_ERROR("Serializing " << boost::core::demangle(typeid(obj).name())
                                 << " saves a " << name
                                 << " that thread_safety_members doesn't list");
  }
}
