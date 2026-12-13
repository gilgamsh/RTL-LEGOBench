#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::pipe_wrap {
struct Parameters {
  static constexpr int DW = 8;
  static constexpr int REG_EN = 1;
  static constexpr int INI = 0;
};
static_assert(Parameters::DW == 8, "Regenerate this fixed companion before changing DW");
static_assert(Parameters::REG_EN == 1, "Regenerate this fixed companion before changing REG_EN");
static_assert(Parameters::INI == 0, "Regenerate this fixed companion before changing INI");
}
