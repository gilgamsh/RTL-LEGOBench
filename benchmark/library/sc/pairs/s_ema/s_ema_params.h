#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::s_ema {
struct Parameters {
  static constexpr int DW = 8;
  static constexpr int K_MAX = 3;
  static constexpr int K_MIN = 1;
};
static_assert(Parameters::DW == 8, "Regenerate this fixed companion before changing DW");
static_assert(Parameters::K_MAX == 3, "Regenerate this fixed companion before changing K_MAX");
static_assert(Parameters::K_MIN == 1, "Regenerate this fixed companion before changing K_MIN");
}
