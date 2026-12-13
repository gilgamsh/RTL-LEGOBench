#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::u_sat {
struct Parameters {
  static constexpr int IW = 6;
  static constexpr int OW = 4;
};
static_assert(Parameters::IW == 6, "Regenerate this fixed companion before changing IW");
static_assert(Parameters::OW == 4, "Regenerate this fixed companion before changing OW");
}
