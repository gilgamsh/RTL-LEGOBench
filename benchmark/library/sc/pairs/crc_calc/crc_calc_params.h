#pragma once
// This companion is an explicitly fixed parameter specialization.
namespace cbb_sc::crc_calc {
struct Parameters {
  static constexpr int DW = 8;
  static constexpr const char* TYPE = "CRC_CCITT";
  static constexpr const char* FIRST = "LSB";
  static constexpr int CW = 16;
};
static_assert(Parameters::DW == 8, "Regenerate this fixed companion before changing DW");
static_assert(Parameters::CW == 16, "Regenerate this fixed companion before changing CW");
}
