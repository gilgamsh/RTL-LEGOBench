#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::mixer {
struct Parameters {
  static constexpr int DW = 4;
  static constexpr int CW = 8;
  static constexpr int FREQ_DOWN = 1;
  static constexpr int PWR_LIMITED = 0;
  static constexpr int NCO_DW = 8;
  static constexpr int PHS_DW = 6;
};
static_assert(Parameters::DW == 4, "Regenerate this fixed companion before changing DW");
static_assert(Parameters::CW == 8, "Regenerate this fixed companion before changing CW");
static_assert(Parameters::FREQ_DOWN == 1, "Regenerate this fixed companion before changing FREQ_DOWN");
static_assert(Parameters::PWR_LIMITED == 0, "Regenerate this fixed companion before changing PWR_LIMITED");
static_assert(Parameters::NCO_DW == 8, "Regenerate this fixed companion before changing NCO_DW");
static_assert(Parameters::PHS_DW == 6, "Regenerate this fixed companion before changing PHS_DW");
}
