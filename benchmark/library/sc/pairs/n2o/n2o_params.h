#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::n2o {
struct Parameters {
  static constexpr int PNUM = 8;
  static constexpr int DWID = 8;
  static constexpr const char* SMODE = "ONEHOT";
};
static_assert(Parameters::PNUM == 8, "Regenerate this fixed companion before changing PNUM");
static_assert(Parameters::DWID == 8, "Regenerate this fixed companion before changing DWID");
}
