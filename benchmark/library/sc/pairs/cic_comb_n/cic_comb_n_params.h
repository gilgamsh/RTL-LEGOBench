#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::cic_comb_n {
struct Parameters {
  static constexpr int DW = 8;
  static constexpr int N = 2;
  static constexpr int M = 3;
};
static_assert(Parameters::DW == 8, "Regenerate this fixed companion before changing DW");
static_assert(Parameters::N == 2, "Regenerate this fixed companion before changing N");
static_assert(Parameters::M == 3, "Regenerate this fixed companion before changing M");
}
