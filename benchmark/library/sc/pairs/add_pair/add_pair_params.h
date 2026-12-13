#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::add_pair {
struct Parameters {
  static constexpr int OPRD_BW = 8;
  static constexpr int OPRD_NUM = 3;
  static constexpr int OPRD_SIGNED = 0;
  static constexpr int OPRD_REG = 0;
};
static_assert(Parameters::OPRD_BW == 8, "Regenerate this fixed companion before changing OPRD_BW");
static_assert(Parameters::OPRD_NUM == 3, "Regenerate this fixed companion before changing OPRD_NUM");
static_assert(Parameters::OPRD_SIGNED == 0, "Regenerate this fixed companion before changing OPRD_SIGNED");
static_assert(Parameters::OPRD_REG == 0, "Regenerate this fixed companion before changing OPRD_REG");
}
