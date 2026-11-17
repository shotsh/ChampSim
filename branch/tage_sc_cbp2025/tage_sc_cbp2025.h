#ifndef BRANCH_TAGE_SC_CBP2025_H
#define BRANCH_TAGE_SC_CBP2025_H

#include "modules.h"

class tage_sc_cbp2025 : public champsim::modules::branch_predictor
{
    bool pred_taken = false;  // predict_branch() result, consumed by last_branch_result()

public:
    tage_sc_cbp2025(champsim::modules::ModuleBuilder builder);
    ~tage_sc_cbp2025() override;
    tage_sc_cbp2025(const tage_sc_cbp2025&) = delete;
    tage_sc_cbp2025& operator=(const tage_sc_cbp2025&) = delete;

    void initialize_branch_predictor() override {}
    bool predict_branch(champsim::address ip, champsim::address predicted_target, bool always_taken, uint8_t branch_type) override;
    void last_branch_result(champsim::address ip, champsim::address branch_target, bool taken, uint8_t branch_type) override;
    void last_branch_result(champsim::address ip, champsim::address branch_target, champsim::address next_ip, bool taken,
                            uint8_t branch_type) override;
};

#endif
