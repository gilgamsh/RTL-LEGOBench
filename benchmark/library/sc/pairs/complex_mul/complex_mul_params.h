#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::complex_mul {
struct Parameters {
  static constexpr int AW = 4;
  static constexpr int BW = 4;
};
static_assert(Parameters::AW == 4, "Regenerate this fixed companion before changing AW");
static_assert(Parameters::BW == 4, "Regenerate this fixed companion before changing BW");
}
