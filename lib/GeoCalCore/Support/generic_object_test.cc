#include "unit_test_support.h"
#include "generic_object.h"
#include "printable.h"
#include "geocal_thread_pool.h"
#include "geocal_serialize_support.h"
#include <mutex>
#include <set>

using namespace GeoCal;

// Small classes for testing the thread safety marking (Phase 8 step 8.6).
// Serializable, so check_thread_safety_members can be tested on them.
namespace GeoCal {
class TsLeaf : public Printable<TsLeaf> {
public:
  GEOCAL_THREAD_SAFE(TsLeaf)
  virtual void print(std::ostream& Os) const { Os << "TsLeaf"; }
private:
  GEOCAL_SERIALIZABLE();
};

// A C++ subclass of a marked class, not marked itself.
class TsLeafSub : public TsLeaf {
public:
  void print(std::ostream& Os) const override { Os << "TsLeafSub"; }
private:
  GEOCAL_SERIALIZABLE();
};

// Never marked.
class TsUnsafe : public Printable<TsUnsafe> {
public:
  virtual void print(std::ostream& Os) const { Os << "TsUnsafe"; }
private:
  GEOCAL_SERIALIZABLE();
};

// A composite. List_b false leaves member b out of thread_safety_members,
// the mistake check_thread_safety_members finds.
class TsHolder : public Printable<TsHolder> {
public:
  GEOCAL_THREAD_SAFE(TsHolder)
  std::shared_ptr<GenericObject> a, b;
  bool list_b = true;
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    thread_safety_add(Res, a);
    if(list_b)
      thread_safety_add(Res, b);
  }
  virtual void print(std::ostream& Os) const { Os << "TsHolder"; }
private:
  GEOCAL_SERIALIZABLE();
};

// A marked subclass whose members are all in its base.
class TsHolderSub : public TsHolder {
public:
  GEOCAL_THREAD_SAFE(TsHolderSub)
  void print(std::ostream& Os) const override { Os << "TsHolderSub"; }
private:
  GEOCAL_SERIALIZABLE();
};
}

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void TsLeaf::serialize([[maybe_unused]] Archive& ar,
                       const unsigned int /* version */)
{
  GEOCAL_GENERIC_BASE(TsLeaf);
}

template<class Archive>
void TsLeafSub::serialize(Archive& ar, const unsigned int /* version */)
{
  GEOCAL_BASE(TsLeafSub, TsLeaf);
  ar& GEOCAL_BASE_OBJECT_NVP(TsLeaf);
}

template<class Archive>
void TsUnsafe::serialize([[maybe_unused]] Archive& ar,
                         const unsigned int /* version */)
{
  GEOCAL_GENERIC_BASE(TsUnsafe);
}

template<class Archive>
void TsHolder::serialize(Archive& ar, const unsigned int /* version */)
{
  GEOCAL_GENERIC_BASE(TsHolder);
  ar& GEOCAL_NVP(a) & GEOCAL_NVP(b);
}

template<class Archive>
void TsHolderSub::serialize(Archive& ar, const unsigned int /* version */)
{
  GEOCAL_BASE(TsHolderSub, TsHolder);
  ar& GEOCAL_BASE_OBJECT_NVP(TsHolder);
}

GEOCAL_EXPORT_KEY(TsLeaf);
GEOCAL_EXPORT_KEY(TsLeafSub);
GEOCAL_EXPORT_KEY(TsUnsafe);
GEOCAL_EXPORT_KEY(TsHolder);
GEOCAL_EXPORT_KEY(TsHolderSub);
GEOCAL_IMPLEMENT(TsLeaf);
GEOCAL_IMPLEMENT(TsLeafSub);
GEOCAL_IMPLEMENT(TsUnsafe);
GEOCAL_IMPLEMENT(TsHolder);
GEOCAL_IMPLEMENT(TsHolderSub);
#endif

BOOST_FIXTURE_TEST_SUITE(generic_object, GlobalFixture)

BOOST_AUTO_TEST_CASE(mark)
{
  BOOST_CHECK(TsLeaf().thread_safety() == ThreadSafety::THREAD_SAFE);
  BOOST_CHECK(TsLeaf().thread_unsafe_reason().empty());
  // The mark isn't inherited.
  TsLeafSub sub;
  BOOST_CHECK(sub.thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  BOOST_CHECK_EQUAL(sub.thread_unsafe_reason(),
                    "GeoCal::TsLeafSub isn't marked thread safe");
  BOOST_CHECK(TsUnsafe().thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
}

BOOST_AUTO_TEST_CASE(composite)
{
  TsHolder h;
  // Null members count as safe.
  BOOST_CHECK(h.thread_safety() == ThreadSafety::THREAD_SAFE);
  h.a = std::make_shared<TsLeaf>();
  h.b = std::make_shared<TsLeaf>();
  BOOST_CHECK(h.thread_safety() == ThreadSafety::THREAD_SAFE);
  auto inner = std::make_shared<TsHolder>();
  inner->a = std::make_shared<TsUnsafe>();
  h.b = inner;
  BOOST_CHECK(h.thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  BOOST_CHECK_EQUAL(h.thread_unsafe_reason(),
                    "GeoCal::TsUnsafe isn't marked thread safe (reached "
                    "through GeoCal::TsHolder -> GeoCal::TsHolder -> "
                    "GeoCal::TsUnsafe)");
  // An unsafe member held by a marked subclass's base.
  TsHolderSub hs;
  hs.a = std::make_shared<TsLeaf>();
  BOOST_CHECK(hs.thread_safety() == ThreadSafety::THREAD_SAFE);
  hs.b = std::make_shared<TsLeafSub>();
  BOOST_CHECK(hs.thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
}

BOOST_AUTO_TEST_CASE(shared_and_cycle)
{
  // One object held twice is visited once, and a cycle ends.
  auto leaf = std::make_shared<TsLeaf>();
  auto h1 = std::make_shared<TsHolder>();
  auto h2 = std::make_shared<TsHolder>();
  h1->a = leaf;
  h1->b = h2;
  h2->a = leaf;
  h2->b = h1;
  BOOST_CHECK(h1->thread_safety() == ThreadSafety::THREAD_SAFE);
  std::vector<const GenericObject*> r = thread_safety_reachable(*h1);
  BOOST_CHECK_EQUAL(r.size(), 3U);
  std::set<const GenericObject*> rs(r.begin(), r.end());
  BOOST_CHECK(rs.contains(h1.get()) && rs.contains(h2.get()) &&
              rs.contains(leaf.get()));
  h2->a = std::make_shared<TsUnsafe>();
  BOOST_CHECK(h1->thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  // Break the cycle, so the objects are freed.
  h2->b.reset();
}

BOOST_AUTO_TEST_CASE(check_members)
{
  if(!have_serialize_supported())
    return;
  auto h = std::make_shared<TsHolder>();
  h->a = std::make_shared<TsLeaf>();
  auto inner = std::make_shared<TsHolderSub>();
  inner->a = std::make_shared<TsLeaf>();
  h->b = inner;
  check_thread_safety_members(h);
  // Leave b out, the mistake the check is for. Then serialization saves
  // inner and its leaf, which the walk doesn't reach. They are thread
  // safe in this test, but the listing has to hold for any member.
  h->list_b = false;
  std::vector<SerializeObjectRecord::Entry> saved;
  {
    SerializeObjectRecord rec;
    (void)serialize_write_string(h);
    saved = rec.objects();
  }
  std::vector<const GenericObject*> r = thread_safety_reachable(*h);
  std::set<const GenericObject*> rs(r.begin(), r.end());
  BOOST_CHECK(rs.contains(h->a.get()));
  BOOST_CHECK(!rs.contains(inner.get()));
  auto rec_find = [&](const GenericObject* Obj) {
    return std::ranges::find(saved, Obj, &SerializeObjectRecord::Entry::obj);
  };
  BOOST_REQUIRE(rec_find(inner.get()) != saved.end());
  BOOST_CHECK(*rec_find(inner.get())->type == typeid(TsHolderSub));
  BOOST_CHECK(rec_find(inner->a.get()) != saved.end());
  // The check reports them although they are thread safe: in use, b
  // could hold anything.
  std::vector<std::string> unlisted = thread_safety_unlisted(h);
  BOOST_CHECK_EQUAL(unlisted.size(), 2U);
  BOOST_CHECK(std::ranges::find(unlisted, "GeoCal::TsHolderSub") !=
              unlisted.end());
  BOOST_CHECK(std::ranges::find(unlisted, "GeoCal::TsLeaf") != unlisted.end());
  // Allowed when the class says it doesn't list them.
  check_thread_safety_members(h, {"TsHolderSub", "TsLeaf"});
  // Not_listed names whole classes.
  BOOST_CHECK(thread_safety_name_is("GeoCal::TsHolder", "TsHolder"));
  BOOST_CHECK(thread_safety_name_is("GeoCal::TsHolder", "GeoCal::TsHolder"));
  BOOST_CHECK(!thread_safety_name_is("GeoCal::TsHolderSub", "TsHolder"));
  BOOST_CHECK(!thread_safety_name_is("GeoCal::OrbitDataImageGroundConnection",
                                     "OrbitData"));
  BOOST_CHECK(thread_safety_name_is("GeoCal::AutoDerivative<double>",
                                    "AutoDerivative"));
  BOOST_CHECK(!thread_safety_name_is("GeoCal::AutoDerivativeRef<double>",
                                     "AutoDerivative"));
  // Recording is off outside a SerializeObjectRecord.
  SerializeObjectRecord rec;
  BOOST_CHECK(rec.objects().empty());
}

BOOST_AUTO_TEST_CASE(parallel_if_safe)
{
  ThreadPool& tp = ThreadPool::thread_pool();
  int nthread_save = tp.number_thread();
  tp.number_thread(4);
  auto run = [&](const GenericObject* Obj) {
    std::mutex m;
    int ntask_used = 0;
    parallel_row_blocks_if_safe({Obj, nullptr}, 100, 8, [&](int, int, int) {
      std::scoped_lock lk(m);
      ++ntask_used;
    });
    return ntask_used;
  };
  auto safe = std::make_shared<TsLeaf>();
  auto unsafe = std::make_shared<TsLeafSub>();
  std::uint64_t count = ThreadPool::serial_run_count();
  BOOST_CHECK_EQUAL(run(safe.get()), 8);
  BOOST_CHECK_EQUAL(ThreadPool::serial_run_count(), count);
  BOOST_CHECK_EQUAL(run(unsafe.get()), 1);
  BOOST_CHECK_EQUAL(ThreadPool::serial_run_count(), count + 1);
  tp.number_thread(nthread_save);
}

BOOST_AUTO_TEST_SUITE_END()
