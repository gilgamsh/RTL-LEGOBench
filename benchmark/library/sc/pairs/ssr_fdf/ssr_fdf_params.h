#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::ssr_fdf {
struct Parameters {
  static constexpr int PHS_FW = 6;
  static constexpr int NCO_FW = 8;
  static constexpr int RDPL = 1;
  static constexpr int CDW = 4;
  static constexpr int CFW = 0;
  static constexpr int IDW = 4;
  static constexpr int IFW = 0;
  static constexpr int ODW = 8;
  static constexpr int OFW = 0;
  static constexpr int COE_NUM = 2;
  static constexpr int IN_REG_EN = 0;
  static constexpr int CSCD_LEN_MAX = 4;
  static constexpr int LVL_REG = 0;
};
static_assert(Parameters::PHS_FW == 6, "Regenerate this fixed companion before changing PHS_FW");
static_assert(Parameters::NCO_FW == 8, "Regenerate this fixed companion before changing NCO_FW");
static_assert(Parameters::RDPL == 1, "Regenerate this fixed companion before changing RDPL");
static_assert(Parameters::CDW == 4, "Regenerate this fixed companion before changing CDW");
static_assert(Parameters::CFW == 0, "Regenerate this fixed companion before changing CFW");
static_assert(Parameters::IDW == 4, "Regenerate this fixed companion before changing IDW");
static_assert(Parameters::IFW == 0, "Regenerate this fixed companion before changing IFW");
static_assert(Parameters::ODW == 8, "Regenerate this fixed companion before changing ODW");
static_assert(Parameters::OFW == 0, "Regenerate this fixed companion before changing OFW");
static_assert(Parameters::COE_NUM == 2, "Regenerate this fixed companion before changing COE_NUM");
static_assert(Parameters::IN_REG_EN == 0, "Regenerate this fixed companion before changing IN_REG_EN");
static_assert(Parameters::CSCD_LEN_MAX == 4, "Regenerate this fixed companion before changing CSCD_LEN_MAX");
static_assert(Parameters::LVL_REG == 0, "Regenerate this fixed companion before changing LVL_REG");
}
