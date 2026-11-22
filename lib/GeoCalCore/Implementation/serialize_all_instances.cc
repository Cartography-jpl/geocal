#include "serialize_all_instances.h"

using namespace GeoCal;

const SerializeInstanceTable& GeoCal::serialize_instances()
{
  // Filled in once; a function local static is initialized once, even
  // with several threads.
  static const SerializeInstanceTable table_once = [] {
    SerializeInstanceTable table;
    add_serialize_instances_geometry(table);
    add_serialize_instances_orbit(table);
    add_serialize_instances_image(table);
    add_serialize_instances_dem(table);
    add_serialize_instances_misc(table);
    add_serialize_instances_basic(table);
    add_serialize_instances_rsm(table);
    return table;
  }();
  return table_once;
}

std::string GeoCal::serialize_test_data_dir()
{
  GlobalFixture f;
  return f.test_data_dir();
}
