#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::cic_intg_n {
struct Parameters {
  static constexpr int IDW = 8;
  static constexpr int N = 2;
  static constexpr int RM = 4;
};
static_assert(Parameters::IDW == 8, "Regenerate this fixed companion before changing IDW");
static_assert(Parameters::N == 2, "Regenerate this fixed companion before changing N");
static_assert(Parameters::RM == 4, "Regenerate this fixed companion before changing RM");
}
