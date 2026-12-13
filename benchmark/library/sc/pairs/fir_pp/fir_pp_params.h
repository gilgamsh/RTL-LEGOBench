#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::fir_pp {
struct Parameters {
  static constexpr int CDW = 4;
  static constexpr int CFW = 0;
  static constexpr int IDW = 4;
  static constexpr int IFW = 0;
  static constexpr int ODW = 8;
  static constexpr int OFW = 0;
  static constexpr int TAP_NUM = 3;
  static constexpr int COPY_NUM = 1;
  static constexpr int VLD_USE = 1;
  static constexpr int IN_REG_EN = 0;
  static constexpr int P_REG_EN = 1;
};
static_assert(Parameters::CDW == 4, "Regenerate this fixed companion before changing CDW");
static_assert(Parameters::CFW == 0, "Regenerate this fixed companion before changing CFW");
static_assert(Parameters::IDW == 4, "Regenerate this fixed companion before changing IDW");
static_assert(Parameters::IFW == 0, "Regenerate this fixed companion before changing IFW");
static_assert(Parameters::ODW == 8, "Regenerate this fixed companion before changing ODW");
static_assert(Parameters::OFW == 0, "Regenerate this fixed companion before changing OFW");
static_assert(Parameters::TAP_NUM == 3, "Regenerate this fixed companion before changing TAP_NUM");
static_assert(Parameters::COPY_NUM == 1, "Regenerate this fixed companion before changing COPY_NUM");
static_assert(Parameters::VLD_USE == 1, "Regenerate this fixed companion before changing VLD_USE");
static_assert(Parameters::IN_REG_EN == 0, "Regenerate this fixed companion before changing IN_REG_EN");
static_assert(Parameters::P_REG_EN == 1, "Regenerate this fixed companion before changing P_REG_EN");
}
