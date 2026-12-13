#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::cic_comb {
struct Parameters {
  static constexpr int IDW = 8;
  static constexpr int ODW = 6;
  static constexpr int M = 3;
};
static_assert(Parameters::IDW == 8, "Regenerate this fixed companion before changing IDW");
static_assert(Parameters::ODW == 6, "Regenerate this fixed companion before changing ODW");
static_assert(Parameters::M == 3, "Regenerate this fixed companion before changing M");
}
