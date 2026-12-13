#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::onehot2bin {
struct Parameters {
  static constexpr int OH_BW = 8;
};
static_assert(Parameters::OH_BW == 8, "Regenerate this fixed companion before changing OH_BW");
}
