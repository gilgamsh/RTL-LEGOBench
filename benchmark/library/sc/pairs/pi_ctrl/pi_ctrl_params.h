#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::pi_ctrl {
struct Parameters {
  static constexpr int IN_DW = 8;
  static constexpr int IN_FW = 2;
  static constexpr int OUT_FW = 3;
  static constexpr int PINC_DW = 8;
  static constexpr int IINC_DW = 8;
  static constexpr int IACC_FW = 3;
  static constexpr int KP_MAX = 2;
  static constexpr int KP_MIN = 1;
  static constexpr int KI_MAX = 2;
  static constexpr int KI_MIN = 1;
};
static_assert(Parameters::IN_DW == 8, "Regenerate this fixed companion before changing IN_DW");
static_assert(Parameters::IN_FW == 2, "Regenerate this fixed companion before changing IN_FW");
static_assert(Parameters::OUT_FW == 3, "Regenerate this fixed companion before changing OUT_FW");
static_assert(Parameters::PINC_DW == 8, "Regenerate this fixed companion before changing PINC_DW");
static_assert(Parameters::IINC_DW == 8, "Regenerate this fixed companion before changing IINC_DW");
static_assert(Parameters::IACC_FW == 3, "Regenerate this fixed companion before changing IACC_FW");
static_assert(Parameters::KP_MAX == 2, "Regenerate this fixed companion before changing KP_MAX");
static_assert(Parameters::KP_MIN == 1, "Regenerate this fixed companion before changing KP_MIN");
static_assert(Parameters::KI_MAX == 2, "Regenerate this fixed companion before changing KI_MAX");
static_assert(Parameters::KI_MIN == 1, "Regenerate this fixed companion before changing KI_MIN");
}
