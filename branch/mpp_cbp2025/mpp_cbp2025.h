#ifndef BRANCH_MPP_CBP2025_H
#define BRANCH_MPP_CBP2025_H

#include <cstdint>

#include "modules.h"

// Keep the bundled internal code out of the header so it stays in one translation unit.
class mpp_cbp2025 : public champsim::modules::branch_predictor
{
  bool pred_taken = false; // Carries the conditional prediction into last_branch_result().

public:
  mpp_cbp2025(champsim::modules::ModuleBuilder builder);
  ~mpp_cbp2025() override;
  mpp_cbp2025(const mpp_cbp2025&) = delete;
  mpp_cbp2025& operator=(const mpp_cbp2025&) = delete;

  void initialize_branch_predictor() override {}
  bool predict_branch(champsim::address ip, champsim::address predicted_target, bool always_taken, uint8_t branch_type) override;
  void last_branch_result(champsim::address ip, champsim::address branch_target, bool taken, uint8_t branch_type) override;
  void last_branch_result(champsim::address ip, champsim::address branch_target, champsim::address next_ip, bool taken, uint8_t branch_type) override;
};

#endif // BRANCH_MPP_CBP2025_H
