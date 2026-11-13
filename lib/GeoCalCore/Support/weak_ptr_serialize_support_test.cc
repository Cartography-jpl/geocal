#include "unit_test_support.h"
#include "generic_object_map.h"
#include "geocal_serialize_support.h"
#include "weak_ptr_serialize_support.h"
#include <thread>
#include <vector>

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
// Test-only classes: no geocal class serializes a weak_ptr, but
// downstream code does (framework's observers). (Backported from
// develop_2_0.)
namespace GeoCal {
// An object that marks itself when written, so weak_ptrs to it are kept.
class WpTarget : public GenericObject {
public:
  explicit WpTarget(int V = 0) : v(V) {}
  int v;
private:
  friend class boost::serialization::access;
  template<class Archive> void serialize(Archive& ar, const unsigned int)
  {
    GEOCAL_GENERIC_BASE(WpTarget);
    add_ptr_serialized_reference(this);
    ar& GEOCAL_NVP(v);
  }
};

// Holds a weak_ptr to a WpTarget.
class WpHolder : public GenericObject {
public:
  WpHolder() {}
  explicit WpHolder(const boost::shared_ptr<WpTarget>& T) : t(T) {}
  boost::weak_ptr<WpTarget> t;
private:
  friend class boost::serialization::access;
  template<class Archive> void serialize(Archive& ar, const unsigned int)
  {
    GEOCAL_GENERIC_BASE(WpHolder);
    ar& GEOCAL_NVP(t);
  }
};

// Writes its member as a separate archive in the middle of the
// enclosing write, as pickling a python object that holds a C++ object
// does.
class NestedWriter : public GenericObject {
public:
  NestedWriter() {}
  explicit NestedWriter(const boost::shared_ptr<GenericObject>& I) : inner(I) {}
  boost::shared_ptr<GenericObject> inner;
private:
  friend class boost::serialization::access;
  template<class Archive> void save(Archive& ar, const unsigned int) const
  {
    GEOCAL_GENERIC_BASE(NestedWriter);
    std::string d = serialize_write_binary(inner);
    ar << GEOCAL_NVP(d);
  }
  template<class Archive> void load(Archive& ar, const unsigned int)
  {
    GEOCAL_GENERIC_BASE(NestedWriter);
    std::string d;
    ar >> GEOCAL_NVP(d);
    inner = serialize_read_binary(d);
  }
  BOOST_SERIALIZATION_SPLIT_MEMBER();
};
} // namespace GeoCal

using namespace GeoCal;

GEOCAL_EXPORT_KEY(WpTarget);
GEOCAL_EXPORT_KEY(WpHolder);
GEOCAL_EXPORT_KEY(NestedWriter);
GEOCAL_IMPLEMENT(WpTarget);
GEOCAL_IMPLEMENT(WpHolder);
GEOCAL_IMPLEMENT(NestedWriter);

namespace {
// "a" a target, "b" (optionally) a nested write, "c" a weak_ptr to
// "a". The map is sorted by key, so "c" is written after "b".
boost::shared_ptr<GenericObjectMap> make_map(bool With_nested)
{
  boost::shared_ptr<GenericObjectMap> m(new GenericObjectMap);
  boost::shared_ptr<WpTarget> a(new WpTarget(5));
  m->set_generic("a", a);
  if(With_nested)
    m->set_generic("b", boost::shared_ptr<NestedWriter>(new NestedWriter(
                            boost::shared_ptr<WpTarget>(new WpTarget(7)))));
  m->set_generic("c", boost::shared_ptr<WpHolder>(new WpHolder(a)));
  return m;
}

// True if the weak_ptr in "c" came back, pointing at "a".
bool has_weak_ptr(GenericObjectMap& M)
{
  boost::shared_ptr<WpTarget> a = M.get<WpTarget>("a");
  boost::shared_ptr<WpHolder> c = M.get<WpHolder>("c");
  return a && c && c->t.lock() == a;
}
} // namespace
#endif

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(weak_ptr_serialize_support, GlobalFixture)

BOOST_AUTO_TEST_CASE(weak_ptr_kept)
{
  if(!have_serialize_supported())
    return;
#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
  boost::shared_ptr<GenericObjectMap> mr =
      serialize_read_string<GenericObjectMap>(
          serialize_write_string(make_map(false)));
  BOOST_CHECK(has_weak_ptr(*mr));
#endif
}

BOOST_AUTO_TEST_CASE(weak_ptr_after_nested_write)
{
  // The nested write used to clear the marks of the enclosing write, so
  // weak_ptrs written after it came back empty.
  if(!have_serialize_supported())
    return;
#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
  boost::shared_ptr<GenericObjectMap> m = make_map(true);
  boost::shared_ptr<GenericObjectMap> mr =
      serialize_read_string<GenericObjectMap>(serialize_write_string(m));
  BOOST_CHECK(has_weak_ptr(*mr));
  BOOST_CHECK_EQUAL(
      boost::dynamic_pointer_cast<WpTarget>(mr->get<NestedWriter>("b")->inner)
          ->v,
      7);
  mr = boost::dynamic_pointer_cast<GenericObjectMap>(
      serialize_read_binary(serialize_write_binary(m)));
  BOOST_REQUIRE(mr);
  BOOST_CHECK(has_weak_ptr(*mr));
  serialize_write("test_out/m.xml", m);
  mr = serialize_read<GenericObjectMap>("test_out/m.xml");
  BOOST_CHECK(has_weak_ptr(*mr));
#endif
}

BOOST_AUTO_TEST_CASE(concurrent_writes_keep_weak_ptr)
{
  // Each write has its own marks (one set per thread, one per write), so
  // two threads writing at once each keep their weak_ptrs.
  if(!have_serialize_supported())
    return;
#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
  std::vector<boost::shared_ptr<GenericObjectMap> > maps;
  maps.push_back(make_map(true));
  maps.push_back(make_map(false));
  std::vector<int> bad(2, 0);
  {
    std::vector<std::thread> threads;
    threads.reserve(2);
    for(std::size_t i = 0; i < 2; ++i)
      threads.emplace_back([&, i] {
        for(int rep = 0; rep < 50; ++rep) {
          boost::shared_ptr<GenericObjectMap> mr =
              boost::dynamic_pointer_cast<GenericObjectMap>(
                  serialize_read_binary(serialize_write_binary(maps[i])));
          if(!mr || !has_weak_ptr(*mr))
            ++bad[i];
        }
      });
    for(std::thread& t : threads)
      t.join();
  }
  BOOST_CHECK_EQUAL(bad[0], 0);
  BOOST_CHECK_EQUAL(bad[1], 0);
#endif
}

BOOST_AUTO_TEST_SUITE_END()
