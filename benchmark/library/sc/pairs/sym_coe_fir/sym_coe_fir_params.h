#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::sym_coe_fir {
struct Parameters {
  static constexpr int CDW = 4;
  static constexpr int CFW = 0;
  static constexpr int IDW = 4;
  static constexpr int IFW = 0;
  static constexpr int ODW = 8;
  static constexpr int OFW = 0;
  static constexpr int TAP_NUM = 3;
  static constexpr int CSCD_LEN_MAX = 4;
  static constexpr int COE_ZERO_MAP = 0;
  static constexpr int LVL_REG = 0;
};
static_assert(Parameters::CDW == 4, "Regenerate this fixed companion before changing CDW");
static_assert(Parameters::CFW == 0, "Regenerate this fixed companion before changing CFW");
static_assert(Parameters::IDW == 4, "Regenerate this fixed companion before changing IDW");
static_assert(Parameters::IFW == 0, "Regenerate this fixed companion before changing IFW");
static_assert(Parameters::ODW == 8, "Regenerate this fixed companion before changing ODW");
static_assert(Parameters::OFW == 0, "Regenerate this fixed companion before changing OFW");
static_assert(Parameters::TAP_NUM == 3, "Regenerate this fixed companion before changing TAP_NUM");
static_assert(Parameters::CSCD_LEN_MAX == 4, "Regenerate this fixed companion before changing CSCD_LEN_MAX");
static_assert(Parameters::COE_ZERO_MAP == 0, "Regenerate this fixed companion before changing COE_ZERO_MAP");
static_assert(Parameters::LVL_REG == 0, "Regenerate this fixed companion before changing LVL_REG");
}
