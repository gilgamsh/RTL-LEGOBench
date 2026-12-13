#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::lpsg_prbs {
struct Parameters {
  static constexpr int LPSG_DW = 8;
  static constexpr int LVL_BW = 2;
  static constexpr int PRBS_N = 7;
  static constexpr int EMA_K_MAX = 3;
  static constexpr int EMA_K_MIN = 1;
  static constexpr int GAIN_DW = 4;
  static constexpr int GAIN_FW = 1;
};
static_assert(Parameters::LPSG_DW == 8, "Regenerate this fixed companion before changing LPSG_DW");
static_assert(Parameters::LVL_BW == 2, "Regenerate this fixed companion before changing LVL_BW");
static_assert(Parameters::PRBS_N == 7, "Regenerate this fixed companion before changing PRBS_N");
static_assert(Parameters::EMA_K_MAX == 3, "Regenerate this fixed companion before changing EMA_K_MAX");
static_assert(Parameters::EMA_K_MIN == 1, "Regenerate this fixed companion before changing EMA_K_MIN");
static_assert(Parameters::GAIN_DW == 4, "Regenerate this fixed companion before changing GAIN_DW");
static_assert(Parameters::GAIN_FW == 1, "Regenerate this fixed companion before changing GAIN_FW");
}
