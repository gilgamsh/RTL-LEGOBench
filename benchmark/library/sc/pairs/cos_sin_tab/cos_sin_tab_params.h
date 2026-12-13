#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::cos_sin_tab {
struct Parameters {
  static constexpr int WAVE_DW = 8;
  static constexpr int WAVE_AM = 100;
  static constexpr int NEG_SIN = 0;
  static constexpr int PHS_DW = 6;
  static constexpr int CH_NUM = 1;
};
static_assert(Parameters::WAVE_DW == 8, "Regenerate this fixed companion before changing WAVE_DW");
static_assert(Parameters::WAVE_AM == 100, "Regenerate this fixed companion before changing WAVE_AM");
static_assert(Parameters::NEG_SIN == 0, "Regenerate this fixed companion before changing NEG_SIN");
static_assert(Parameters::PHS_DW == 6, "Regenerate this fixed companion before changing PHS_DW");
static_assert(Parameters::CH_NUM == 1, "Regenerate this fixed companion before changing CH_NUM");
}
