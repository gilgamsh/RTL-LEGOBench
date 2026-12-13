#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::u_msum {
struct Parameters {
  static constexpr int DW = 8;
  static constexpr int N_MAX = 8;
};
static_assert(Parameters::DW == 8, "Regenerate this fixed companion before changing DW");
static_assert(Parameters::N_MAX == 8, "Regenerate this fixed companion before changing N_MAX");
}
