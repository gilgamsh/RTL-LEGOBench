#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::gray2bin {
struct Parameters {
  static constexpr int BW = 8;
};
static_assert(Parameters::BW == 8, "Regenerate this fixed companion before changing BW");
}
