// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the S1 pair.
// S1.sv is a purely combinational 6-bit to 4-bit lookup table; the table
// below is the contract, shared by M_A and M_P.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace S1 {

struct Params {
  static constexpr int kInWidth = 6;
  static constexpr int kOutWidth = 4;
  static constexpr std::uint64_t kOutMask = mask_of(kOutWidth);

  // o_data for every i_data, taken verbatim from the RTL case statement.
  static constexpr int kTable[1 << kInWidth] = {14, 0, 4, 15, 13, 7, 1, 4, 2, 14, 15, 2, 11, 13, 8, 1, 3, 10, 10, 6, 6, 12, 12, 11, 5, 9, 9, 5, 0, 3, 7, 8, 4, 15, 1, 12, 14, 8, 8, 2, 13, 4, 6, 9, 2, 1, 11, 7, 15, 5, 12, 11, 9, 3, 7, 14, 3, 10, 10, 0, 5, 6, 0, 13};

  static std::uint64_t lookup(std::uint64_t i_data) {
    return static_cast<std::uint64_t>(
        kTable[i_data & mask_of(kInWidth)]);
  }
};

}  // namespace S1
}  // namespace cbb_sc
