// Python bindings for geocal_thread_pool.h (converted from geocal_thread_pool.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_thread_pool.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_geocal_thread_pool(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ThreadPool");
    nb::class_<ThreadPool> c(m, "ThreadPool", doc(), nb::dynamic_attr(),
                             nb::is_weak_referenceable());
    // The singleton: a reference, not a copy.
    c.def_static("thread_pool", &ThreadPool::thread_pool,
                 nb::rv_policy::reference, doc("thread_pool"));
    c.def_static("serial_run_count", &ThreadPool::serial_run_count,
                 doc("serial_run_count"));
    c.def("wait_tasks_finish", &ThreadPool::wait_tasks_finish,
          doc("wait_tasks_finish"));
    c.def_prop_rw(
        "number_thread",
        nb::overload_cast<>(&ThreadPool::number_thread, nb::const_),
        [](ThreadPool& self, const int& v) { self.number_thread(v); },
        doc("number_thread"));
    c.def_ro_static("default_number_thread",
                    &ThreadPool::default_number_thread);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<ThreadPool>();
  }
}
