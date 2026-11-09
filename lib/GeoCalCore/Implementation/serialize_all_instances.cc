#include "serialize_all_instances.h"

using namespace GeoCal;

const SerializeInstanceTable& GeoCal::serialize_instances()
{
  static SerializeInstanceTable table;
  static bool filled = false;
  if(!filled) {
    add_serialize_instances_geometry(table);
    add_serialize_instances_orbit(table);
    add_serialize_instances_image(table);
    add_serialize_instances_dem(table);
    add_serialize_instances_misc(table);
    add_serialize_instances_basic(table);
    add_serialize_instances_rsm(table);
    filled = true;
  }
  return table;
}

std::string GeoCal::serialize_test_data_dir()
{
  GlobalFixture f;
  return f.test_data_dir();
}
