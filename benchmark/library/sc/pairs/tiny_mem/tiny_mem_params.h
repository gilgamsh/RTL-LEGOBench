#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::tiny_mem {
struct Parameters {
  static constexpr int DEPTH = 8;
  static constexpr int DATA_BW = 8;
  static constexpr int OUT_REG_EN = 1;
};
static_assert(Parameters::DEPTH == 8, "Regenerate this fixed companion before changing DEPTH");
static_assert(Parameters::DATA_BW == 8, "Regenerate this fixed companion before changing DATA_BW");
static_assert(Parameters::OUT_REG_EN == 1, "Regenerate this fixed companion before changing OUT_REG_EN");
}
