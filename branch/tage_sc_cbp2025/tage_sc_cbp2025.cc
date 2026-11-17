#include "tage_sc_cbp2025.h"

#include <array>
#include <assert.h>
#include <inttypes.h>
#include <iostream>
#include <math.h>
#include <stdexcept>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unordered_map>
#include <vector>

// Other CBP predictors in the same binary define file-scope tables with the same names, so this source gets internal linkage.
// Its system headers are included above so that the unnamed namespace holds only the predictor's own names.
namespace
{
#include "my_cond_branch_predictor.inc"  // CBP2025 code (global cbp2025 instance at line 2271; .inc to avoid ChampSim auto-include)
} // namespace
#include "instruction.h"               // BRANCH_* constants

// CBP2025 predictor instance: defined as `static CBP2025 cbp2025;` at end of
// my_cond_branch_predictor.h (line 2271). Available in this TU via the #include above.

champsim::modules::branch_predictor::register_module<tage_sc_cbp2025> tage_sc_cbp2025_register("tage_sc_cbp2025");

namespace
{
int live_instances = 0;  // the predictor state lives in the global cbp2025 above
}

tage_sc_cbp2025::tage_sc_cbp2025(champsim::modules::ModuleBuilder /*builder*/)
{
    if (live_instances > 0)
        throw std::runtime_error("tage_sc_cbp2025 keeps its tables in a global, so only one instance can exist");
    ++live_instances;
}

tage_sc_cbp2025::~tage_sc_cbp2025() { --live_instances; }

// ChampSim branch_type -> CBP2025 brtype conversion (2-stage switch)
static int champsim_to_cbp_brtype(uint8_t branch_type)
{
    int brtype = 0;
    switch (branch_type) {
        case BRANCH_INDIRECT:       // 1
        case BRANCH_INDIRECT_CALL:  // 4
        case BRANCH_RETURN:         // 5
        case BRANCH_OTHER:          // 6
            brtype = 2;
            break;
        default:  // BRANCH_DIRECT_JUMP(0), BRANCH_CONDITIONAL(2), BRANCH_DIRECT_CALL(3)
            brtype = 0;
            break;
    }
    switch (branch_type) {
        case BRANCH_CONDITIONAL:  // 2
        case BRANCH_OTHER:        // 6
            brtype += 1;
            break;
    }
    return brtype;
}

bool tage_sc_cbp2025::predict_branch(champsim::address ip, champsim::address /*predicted_target*/,
                                      bool always_taken, uint8_t branch_type)
{
    if (branch_type == BRANCH_CONDITIONAL) {
        pred_taken = cbp2025.predict(0, 0, ip.to<uint64_t>());
        return pred_taken;
    }
    // Non-conditional branch: follow BTB prediction
    return always_taken;
}

void tage_sc_cbp2025::last_branch_result(champsim::address, champsim::address, bool, uint8_t)
{
    throw std::logic_error("tage_sc_cbp2025 needs next_ip: call the overload that takes it");
}

void tage_sc_cbp2025::last_branch_result(champsim::address branch_ip, champsim::address branch_target_addr,
                                          champsim::address next_ip_addr, bool taken, uint8_t branch_type)
{
    const uint64_t ip = branch_ip.to<uint64_t>();
    const uint64_t branch_target = branch_target_addr.to<uint64_t>();
    const uint64_t next_ip = next_ip_addr.to<uint64_t>();
    int brtype = champsim_to_cbp_brtype(branch_type);
    uint64_t nextPC = taken ? branch_target : next_ip;  // exact nextPC for not-taken branches

    if (branch_type == BRANCH_CONDITIONAL) {
        // update(): train TAGE/SC tables using actual outcome
        // HistoryUpdate(): update global/path history, must be called separately
        cbp2025.update(ip, taken, pred_taken, branch_target, cbp2025.active_hist);
        cbp2025.HistoryUpdate(ip, brtype, taken, nextPC);
    } else {
        // Non-conditional: skip table training, but record in global/path history
        cbp2025.TrackOtherInst(ip, brtype, taken, nextPC);
    }
}
