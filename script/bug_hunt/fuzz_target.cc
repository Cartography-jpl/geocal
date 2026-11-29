// Step F7.2: the libFuzzer program for the pure string parsers. One program,
// the parser is picked with the environment variable FUZZ_TARGET:
//
//   time_unix  the built in CCSDS time parser
//   time       Time::parse_time (CSPICE's str2et when SPICE is there)
//   tre_NAME   the RSM TRE readers: id, adj_a, adj_b, dcov_a, icov_b, grid,
//              ms, rp
//   des_pos, des_att   PosCsephb and AttCsattb DES
//   xml, bin   an archive in memory
//
// A std::exception from the parser is the right answer for bad input. A
// sanitizer report, a crash, a hang (-timeout) or another exception type
// stops the run and is a finding. Built by fuzz_build.sh, run by
// fuzz_run.sh.
#include "geocal_time.h"
#include "orbit_des.h"
#include "rsm_adjustable_parameter_a.h"
#include "rsm_adjustable_parameter_b.h"
#include "rsm_direct_covariance_a.h"
#include "rsm_grid.h"
#include "rsm_id.h"
#include "rsm_indirect_covariance_b.h"
#include "rsm_multi_section.h"
#include "rsm_rational_polynomial.h"
#include "serialize_function.h"
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <sstream>
#include <string>

using namespace GeoCal;

namespace {
std::string target;
}

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
  const char* t = getenv("FUZZ_TARGET");
  if(!t) {
    std::cerr << "FUZZ_TARGET is not set\n";
    exit(2);
  }
  target = t;
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* Data, size_t Size)
{
  std::string s(reinterpret_cast<const char*>(Data), Size);
  try {
    if(target == "time_unix")
      (void)Time::_unix_toolkit_time_interface->parse_time(s);
    else if(target == "time")
      (void)Time::parse_time(s);
    else if(target == "tre_id")
      (void)RsmId::read_tre_string(s);
    else if(target == "tre_adj_a")
      (void)RsmAdjustableParameterA::read_tre_string(s);
    else if(target == "tre_adj_b")
      (void)RsmAdjustableParameterB::read_tre_string(s);
    else if(target == "tre_dcov_a")
      (void)RsmDirectCovarianceA::read_tre_string(s);
    else if(target == "tre_icov_b")
      (void)RsmIndirectCovarianceB::read_tre_string(s);
    else if(target == "tre_grid")
      (void)RsmGrid::read_tre_string(s);
    else if(target == "tre_ms")
      (void)RsmMultiSection::read_tre_string(s);
    else if(target == "tre_rp")
      (void)RsmRationalPolynomial::read_tre_string(s);
    else if(target == "des_pos") {
      std::istringstream in(s);
      (void)PosCsephb::des_read(in);
    } else if(target == "des_att") {
      std::istringstream in(s);
      (void)AttCsattb::des_read(in);
    } else if(target == "xml")
      (void)serialize_read_generic_string(s);
    else if(target == "bin")
      (void)serialize_read_binary_generic_string(s);
    else {
      std::cerr << "unknown FUZZ_TARGET " << target << "\n";
      exit(2);
    }
  } catch(const std::exception&) {
    // The right answer for input that is wrong.
  }
  return 0;
}
