// Included (g++ -include) ahead of each ECOSTRESS source that
// ecostress_archive_check is built from, so the unchanged ecostress-level1
// master compiles against geocal 2.0. Anything added here is something
// ECOSTRESS has to change for geocal 2.0; see
// claude_notes/ecostress_golden_archives_plan.md.
#pragma once
#include "geocal/geocal_exception.h"

namespace Ecostress {
// These were macros in geocal 1.x, so ECOSTRESS calls them unqualified.
using GeoCal::range_check;
using GeoCal::range_check_inclusive;
using GeoCal::range_min_check;
} // namespace Ecostress
