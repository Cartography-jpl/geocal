#pragma once
#include "global_fixture.h"
#include "serialize_function.h"
#include "generic_object.h"
#include "observer.h"
#include <boost/test/unit_test.hpp>
#include <boost/test/tools/floating_point_comparison.hpp>
#include <boost/core/demangle.hpp>
#include <algorithm>
#include <exception>
#include <locale>
#include <memory>
#include <mutex>
#include <string>
#include <set>
#include <unordered_set>
#include <vector>

//-----------------------------------------------------------------------
/// Check for two matrixes being equal
//-----------------------------------------------------------------------

#define BOOST_CHECK_MATRIX_CLOSE_TOL(A, B, tol)                                \
  BOOST_CHECK_LT(max(abs((A) - (B))), tol)
#define BOOST_CHECK_MATRIX_CLOSE(A, B) BOOST_CHECK_MATRIX_CLOSE_TOL(A, B, 1e-8)

//-----------------------------------------------------------------------
/// Counts the notify_update calls it gets. Register it with
/// add_observer on the object to watch.
//-----------------------------------------------------------------------

template<class T> class CountObserver : public GeoCal::Observer<T> {
public:
  void notify_update(const T& UNUSED(Observed_object)) override { ++count; }
  int count = 0;
};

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
/// For a test's own std::thread bodies: an exception that leaves a
/// thread function calls std::terminate, which ends the whole test
/// program (finding 161: a failed SPICE kernel read in a worker). Wrap
/// each body, and after joining call rethrow, which rethrows the first
/// exception a body threw in the test's own thread, so the test case
/// fails normally:
///
///   ThreadErrors errs;
///   th.emplace_back(errs.wrap([&] { ... }));
///   for(auto& t : th) t.join();
///   errs.rethrow();
//-----------------------------------------------------------------------

class ThreadErrors {
public:
  template<class F> auto wrap(F Body)
  {
    return [this, Body = std::move(Body)]() mutable {
      try {
        Body();
      } catch(...) {
        const std::scoped_lock lk(m_);
        if(!first_)
          first_ = std::current_exception();
      }
    };
  }
  void rethrow()
  {
    const std::scoped_lock lk(m_);
    if(first_)
      std::rethrow_exception(first_);
  }
private:
  std::mutex m_;
  std::exception_ptr first_;
};

//-----------------------------------------------------------------------
/// True if the demangled class name Name is the class N: N is the whole
/// name, with or without "GeoCal::", and for a template (Name
/// "GeoCal::AutoDerivative<double>") N can be the name up to the '<'.
/// So "OrbitData" isn't OrbitDataImageGroundConnection.
//-----------------------------------------------------------------------

inline bool thread_safety_name_is(const std::string& Name, const std::string& N)
{
  std::string base = Name.substr(0, Name.find('<'));
  for(const std::string& n : {Name, base}) {
    if(n == N || n == "GeoCal::" + N)
      return true;
  }
  return false;
}

//-----------------------------------------------------------------------
/// Check that Obj's thread_safety_members lists everything it holds:
/// every GenericObject that serializing Obj saves must be reached by
/// the thread safety walk (GenericObject::thread_safety). A member a
/// marked class forgets to list would otherwise never be checked.
///
/// The listing has to hold for whatever a member points to in use, not
/// just in this test, so a member is checked whether or not the test's
/// object for it is thread safe. The exceptions:
/// - Values whose class is fixed by the declaration (a Time, an
///   AutoDerivative): nothing else can be put there, and those classes
///   are marked.
/// - The classes named in Not_listed (whole names, see
///   thread_safety_name_is): members a class fills in lazily, which it
///   doesn't list (see GenericObject), and what they hold.
///
/// thread_safety_unlisted returns the classes of the objects that fail
/// this (for testing the check itself). check_thread_safety_members
/// reports each as a test error, and does nothing without
/// serialization. This checks Obj as it is: a null
/// member is neither saved nor reached, so give it an object with every
/// optional member set.
//-----------------------------------------------------------------------

inline std::vector<std::string>
thread_safety_unlisted(const std::shared_ptr<GeoCal::GenericObject>& Obj,
                       const std::vector<std::string>& Not_listed = {})
{
  static const std::vector<std::string> value_class = {
      "Time", "TimeWithDerivative", "AutoDerivative", "FrameCoordinate",
      "FrameCoordinateWithDerivative"};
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
  auto allowed = [](const std::vector<std::string>& L,
                    const std::string& Name) {
    return std::ranges::any_of(L, [&](const std::string& N) {
      return thread_safety_name_is(Name, N);
    });
  };
  // Only the recorded class is used, never the saved pointer itself (an
  // object made and destroyed while saving would be gone).
  // Each object is recorded twice (serialize_write_string saves once to
  // mark the pointers, then writes), so report each once.
  std::vector<std::string> res;
  std::set<std::pair<const GeoCal::GenericObject*, const std::type_info*>> done;
  for(const auto& e : saved) {
    if(reached_set.contains(e.obj) || !done.emplace(e.obj, e.type).second)
      continue;
    std::string name = boost::core::demangle(e.type->name());
    if(!allowed(value_class, name) && !allowed(Not_listed, name))
      res.push_back(name);
  }
  return res;
}

inline void
check_thread_safety_members(const std::shared_ptr<GeoCal::GenericObject>& Obj,
                            const std::vector<std::string>& Not_listed = {})
{
  if(!GeoCal::have_serialize_supported())
    return;
  const GeoCal::GenericObject& obj = *Obj;
  for(const std::string& name : thread_safety_unlisted(Obj, Not_listed))
    BOOST_ERROR("Serializing " << boost::core::demangle(typeid(obj).name())
                               << " saves a " << name
                               << " that thread_safety_members doesn't list");
}
