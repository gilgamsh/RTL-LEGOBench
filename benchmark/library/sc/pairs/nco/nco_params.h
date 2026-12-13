#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::nco {
struct Parameters {
  static constexpr int PHS_FW = 6;
  static constexpr int NCO_FW = 8;
  static constexpr int FREQ_DW = 9;
  static constexpr int RND_EN = 0;
};
static_assert(Parameters::PHS_FW == 6, "Regenerate this fixed companion before changing PHS_FW");
static_assert(Parameters::NCO_FW == 8, "Regenerate this fixed companion before changing NCO_FW");
static_assert(Parameters::FREQ_DW == 9, "Regenerate this fixed companion before changing FREQ_DW");
static_assert(Parameters::RND_EN == 0, "Regenerate this fixed companion before changing RND_EN");
}
