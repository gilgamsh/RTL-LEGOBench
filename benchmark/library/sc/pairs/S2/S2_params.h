// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the S2 pair.
// S2.sv is a purely combinational 6-bit to 4-bit lookup table; the table
// below is the contract, shared by M_A and M_P.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace S2 {

struct Params {
  static constexpr int kInWidth = 6;
  static constexpr int kOutWidth = 4;
  static constexpr std::uint64_t kOutMask = mask_of(kOutWidth);

  // o_data for every i_data, taken verbatim from the RTL case statement.
  static constexpr int kTable[1 << kInWidth] = {15, 3, 1, 13, 8, 4, 14, 7, 6, 15, 11, 2, 3, 8, 4, 14, 9, 12, 7, 0, 2, 1, 13, 10, 12, 6, 0, 9, 5, 11, 10, 5, 0, 13, 14, 8, 7, 10, 11, 1, 10, 3, 4, 15, 13, 4, 1, 2, 5, 11, 8, 6, 12, 7, 6, 12, 9, 0, 3, 5, 2, 14, 15, 9};

  static std::uint64_t lookup(std::uint64_t i_data) {
    return static_cast<std::uint64_t>(
        kTable[i_data & mask_of(kInWidth)]);
  }
};

}  // namespace S2
}  // namespace cbb_sc
