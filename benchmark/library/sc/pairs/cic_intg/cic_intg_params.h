#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::cic_intg {
struct Parameters {
  static constexpr int IDW = 8;
  static constexpr int ODW = 12;
};
static_assert(Parameters::IDW == 8, "Regenerate this fixed companion before changing IDW");
static_assert(Parameters::ODW == 12, "Regenerate this fixed companion before changing ODW");
}
