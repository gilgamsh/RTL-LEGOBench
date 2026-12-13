#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::dly_mem {
struct Parameters {
  static constexpr int DW = 8;
  static constexpr int DEPTH = 8;
  static constexpr const char* MEM_STYLE = "TINY_MEM";
  static constexpr const char* EARLY_DATA = "ZERO";
  static constexpr const char* ECC_MODE = "NONE";
};
static_assert(Parameters::DW == 8, "Regenerate this fixed companion before changing DW");
static_assert(Parameters::DEPTH == 8, "Regenerate this fixed companion before changing DEPTH");
}
