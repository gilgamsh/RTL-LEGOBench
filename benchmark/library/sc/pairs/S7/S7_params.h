// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the S7 pair.
// S7.sv is a purely combinational 6-bit to 4-bit lookup table; the table
// below is the contract, shared by M_A and M_P.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace S7 {

struct Params {
  static constexpr int kInWidth = 6;
  static constexpr int kOutWidth = 4;
  static constexpr std::uint64_t kOutMask = mask_of(kOutWidth);

  // o_data for every i_data, taken verbatim from the RTL case statement.
  static constexpr int kTable[1 << kInWidth] = {4, 13, 11, 0, 2, 11, 14, 7, 15, 4, 0, 9, 8, 1, 13, 10, 3, 14, 12, 3, 9, 5, 7, 12, 5, 2, 10, 15, 6, 8, 1, 6, 1, 6, 4, 11, 11, 13, 13, 8, 12, 1, 3, 4, 7, 10, 14, 7, 10, 9, 15, 5, 6, 0, 8, 15, 0, 14, 5, 2, 9, 3, 2, 12};

  static std::uint64_t lookup(std::uint64_t i_data) {
    return static_cast<std::uint64_t>(
        kTable[i_data & mask_of(kInWidth)]);
  }
};

}  // namespace S7
}  // namespace cbb_sc
