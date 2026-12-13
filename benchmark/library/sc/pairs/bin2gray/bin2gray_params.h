#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::bin2gray {
struct Parameters {
  static constexpr int BW = 8;
  static constexpr int REG_EN = 1;
};
static_assert(Parameters::BW == 8, "Regenerate this fixed companion before changing BW");
static_assert(Parameters::REG_EN == 1, "Regenerate this fixed companion before changing REG_EN");
}
