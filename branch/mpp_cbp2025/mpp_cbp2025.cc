// Jimenez MPP on top of the bundled CBP2016 TAGE-SC-L core.
// Keep the internal *.inc files in this TU only, and keep the include order.
// Avoid unqualified branch_predictor here because the bundled code defines a global one.

#include "mpp_cbp2025.h"
#include "instruction.h"

#include <array>
#include <assert.h>
#include <cstdint>
#include <ctype.h>
#include <inttypes.h>
#include <iostream>
#include <list>
#include <map>
#include <math.h>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include <unordered_map>
#include <vector>

// Other CBP predictors in the same binary define file-scope tables with the same names, so these sources get internal linkage.
// Their system headers are included above so that the unnamed namespace holds only the predictor's own names.
namespace
{
#include "internal/sim_common_structs.inc"
#include "internal/cbp2016_tage_sc_l.inc"
#include "internal/my_cond_branch_predictor.inc"
} // namespace

namespace
{
// Keep BRANCH_OTHER non-conditional so stale pred_taken never enters conditional history handling.
static int champsim_to_cbp_brtype(uint8_t branch_type)
{
  switch (branch_type) {
  case BRANCH_DIRECT_JUMP:
    return 0; // uncond direct
  case BRANCH_INDIRECT:
    return 2; // uncond indirect
  case BRANCH_CONDITIONAL:
    return 1; // cond
  case BRANCH_DIRECT_CALL:
    return 0; // uncond direct (call)
  case BRANCH_INDIRECT_CALL:
    return 2; // uncond indirect (call)
  case BRANCH_RETURN:
    return 2; // uncond indirect (return)
  case BRANCH_OTHER:
    return 2; // safe non-conditional fallback
  default:
    return 2;
  }
}

// BRANCH_OTHER uses the same indirect fallback here.
static InstClass champsim_to_inst_class(uint8_t branch_type)
{
  switch (branch_type) {
  case BRANCH_DIRECT_JUMP:
    return InstClass::uncondDirectBranchInstClass;
  case BRANCH_INDIRECT:
    return InstClass::uncondIndirectBranchInstClass;
  case BRANCH_CONDITIONAL:
    return InstClass::condBranchInstClass;
  case BRANCH_DIRECT_CALL:
    return InstClass::callDirectInstClass;
  case BRANCH_INDIRECT_CALL:
    return InstClass::callIndirectInstClass;
  case BRANCH_RETURN:
    return InstClass::ReturnInstClass;
  case BRANCH_OTHER:
    return InstClass::uncondIndirectBranchInstClass;
  default:
    return InstClass::uncondIndirectBranchInstClass;
  }
}
} // namespace

champsim::modules::branch_predictor::register_module<mpp_cbp2025> mpp_cbp2025_register("mpp_cbp2025");

namespace
{
int live_instances = 0; // The predictor state lives in the bundled globals.
}

mpp_cbp2025::mpp_cbp2025(champsim::modules::ModuleBuilder /*builder*/)
{
  if (live_instances > 0)
    throw std::runtime_error("mpp_cbp2025 keeps its tables in globals, so only one instance can exist");
  ++live_instances;
}

mpp_cbp2025::~mpp_cbp2025() { --live_instances; }

// Keep the combined predictor order: TAGE-SC-L first, then MPP.
bool mpp_cbp2025::predict_branch(champsim::address branch_ip, champsim::address /*predicted_target*/, bool always_taken, uint8_t branch_type)
{
  const uint64_t ip = branch_ip.to<uint64_t>();
  if (branch_type == BRANCH_CONDITIONAL) {
    const bool tage_pred = cbp2016_tage_sc_l.predict(0, 0, ip);
    pred_taken = cond_predictor_impl.predict(0, 0, ip, tage_pred);
    return pred_taken;
  }
  return always_taken;
}

// Keep the history/update order aligned with the combined predictor.
void mpp_cbp2025::last_branch_result(champsim::address, champsim::address, bool, uint8_t)
{
  throw std::logic_error("mpp_cbp2025 needs next_ip: call the overload that takes it");
}

void mpp_cbp2025::last_branch_result(champsim::address branch_ip, champsim::address branch_target_addr, champsim::address next_ip_addr, bool taken,
                                     uint8_t branch_type)
{
  const uint64_t ip = branch_ip.to<uint64_t>();
  const uint64_t branch_target = branch_target_addr.to<uint64_t>();
  const uint64_t next_ip = next_ip_addr.to<uint64_t>();
  const int brtype = champsim_to_cbp_brtype(branch_type);
  const uint64_t nextPC = taken ? branch_target : next_ip; // Use next_ip for not-taken branches.

  if (branch_type == BRANCH_CONDITIONAL) {
    cbp2016_tage_sc_l.history_update(0, 0, ip, brtype, pred_taken, taken, nextPC);
    cond_predictor_impl.history_update(0, 0, ip, taken, nextPC);
    cbp2016_tage_sc_l.update(0, 0, ip, taken, pred_taken, nextPC);
    cond_predictor_impl.update(0, 0, ip, taken, pred_taken, nextPC);
  } else {
    cbp2016_tage_sc_l.TrackOtherInst(ip, brtype, pred_taken, taken, nextPC);
    cond_predictor_impl.nonconditional_history_update(0, 0, ip, taken, nextPC, champsim_to_inst_class(branch_type));
  }
}
