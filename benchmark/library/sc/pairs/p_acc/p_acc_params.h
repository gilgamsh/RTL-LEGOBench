#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::p_acc {
struct Parameters {
  static constexpr int IN_DW = 8;
  static constexpr int IN_FW = 2;
  static constexpr int OUT_DW = 8;
  static constexpr int OUT_FW = 2;
  static constexpr int ACC_FW = 3;
  static constexpr int K_MAX = 2;
  static constexpr int K_MIN = 1;
};
static_assert(Parameters::IN_DW == 8, "Regenerate this fixed companion before changing IN_DW");
static_assert(Parameters::IN_FW == 2, "Regenerate this fixed companion before changing IN_FW");
static_assert(Parameters::OUT_DW == 8, "Regenerate this fixed companion before changing OUT_DW");
static_assert(Parameters::OUT_FW == 2, "Regenerate this fixed companion before changing OUT_FW");
static_assert(Parameters::ACC_FW == 3, "Regenerate this fixed companion before changing ACC_FW");
static_assert(Parameters::K_MAX == 2, "Regenerate this fixed companion before changing K_MAX");
static_assert(Parameters::K_MIN == 1, "Regenerate this fixed companion before changing K_MIN");
}
