#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::s_sat_tru_reg {
struct Parameters {
  static constexpr int IDW = 9;
  static constexpr int IFW = 5;
  static constexpr int ODW = 7;
  static constexpr int OFW = 4;
  static constexpr const char* TRU_MODE = "FLOOR";
};
static_assert(Parameters::IDW == 9, "Regenerate this fixed companion before changing IDW");
static_assert(Parameters::IFW == 5, "Regenerate this fixed companion before changing IFW");
static_assert(Parameters::ODW == 7, "Regenerate this fixed companion before changing ODW");
static_assert(Parameters::OFW == 4, "Regenerate this fixed companion before changing OFW");
}
