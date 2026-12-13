// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the S4 pair.
// S4.sv is a purely combinational 6-bit to 4-bit lookup table; the table
// below is the contract, shared by M_A and M_P.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace S4 {

struct Params {
  static constexpr int kInWidth = 6;
  static constexpr int kOutWidth = 4;
  static constexpr std::uint64_t kOutMask = mask_of(kOutWidth);

  // o_data for every i_data, taken verbatim from the RTL case statement.
  static constexpr int kTable[1 << kInWidth] = {7, 13, 13, 8, 14, 11, 3, 5, 0, 6, 6, 15, 9, 0, 10, 3, 1, 4, 2, 7, 8, 2, 5, 12, 11, 1, 12, 10, 4, 14, 15, 9, 10, 3, 6, 15, 9, 0, 0, 6, 12, 10, 11, 1, 7, 13, 13, 8, 15, 9, 1, 4, 3, 5, 14, 11, 5, 12, 2, 7, 8, 2, 4, 14};

  static std::uint64_t lookup(std::uint64_t i_data) {
    return static_cast<std::uint64_t>(
        kTable[i_data & mask_of(kInWidth)]);
  }
};

}  // namespace S4
}  // namespace cbb_sc
