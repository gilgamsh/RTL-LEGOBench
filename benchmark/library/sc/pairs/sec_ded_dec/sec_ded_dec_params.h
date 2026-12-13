// SPDX-License-Identifier: MIT
// Default DW=32 specialization; independent functional and bit-matrix models.
#pragma once
#include <systemc>
#include <array>
#include <cstdint>
namespace cbb_sc::sec_ded_dec {
inline constexpr int DW=32, CW=7;
static_assert(DW==32 && CW==7, "This companion validates DW=32 only; regenerate and verify matrices for other widths.");
inline constexpr std::array<unsigned,DW> columns = {7, 56, 67, 76, 112, 11, 52, 69, 26, 35, 44, 81, 82, 13, 37, 42, 84, 88, 98, 14, 49, 50, 73, 100, 19, 28, 38, 74, 97, 21, 25, 70};
inline constexpr std::array<std::uint32_t,CW> rows = {0x71506aa5U, 0x8d2c9325U, 0xa68964c9U, 0x4a4aa52aU, 0x63331952U, 0x14b4c652U, 0x98c7189cU};
}
