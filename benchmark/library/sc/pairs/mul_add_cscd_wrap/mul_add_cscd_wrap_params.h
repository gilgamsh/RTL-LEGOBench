#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::mul_add_cscd_wrap {
struct Parameters {
  static constexpr int CDW = 4;
  static constexpr int IDW = 4;
  static constexpr int VLD_USE = 1;
  static constexpr int PRE_ADD_EN = 1;
  static constexpr int IN_REG_EN = 1;
  static constexpr int P_REG_EN = 1;
  static constexpr int CSCD_REG_EN = 1;
  static constexpr int CSCD_DW = 12;
  static constexpr int CSCD_HEAD = 0;
  static constexpr int CSCD_TAIL = 1;
};
static_assert(Parameters::CDW == 4, "Regenerate this fixed companion before changing CDW");
static_assert(Parameters::IDW == 4, "Regenerate this fixed companion before changing IDW");
static_assert(Parameters::VLD_USE == 1, "Regenerate this fixed companion before changing VLD_USE");
static_assert(Parameters::PRE_ADD_EN == 1, "Regenerate this fixed companion before changing PRE_ADD_EN");
static_assert(Parameters::IN_REG_EN == 1, "Regenerate this fixed companion before changing IN_REG_EN");
static_assert(Parameters::P_REG_EN == 1, "Regenerate this fixed companion before changing P_REG_EN");
static_assert(Parameters::CSCD_REG_EN == 1, "Regenerate this fixed companion before changing CSCD_REG_EN");
static_assert(Parameters::CSCD_DW == 12, "Regenerate this fixed companion before changing CSCD_DW");
static_assert(Parameters::CSCD_HEAD == 0, "Regenerate this fixed companion before changing CSCD_HEAD");
static_assert(Parameters::CSCD_TAIL == 1, "Regenerate this fixed companion before changing CSCD_TAIL");
}
