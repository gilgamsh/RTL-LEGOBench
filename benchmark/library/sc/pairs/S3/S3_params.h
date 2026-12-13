// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the S3 pair.
// S3.sv is a purely combinational 6-bit to 4-bit lookup table; the table
// below is the contract, shared by M_A and M_P.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace S3 {

struct Params {
  static constexpr int kInWidth = 6;
  static constexpr int kOutWidth = 4;
  static constexpr std::uint64_t kOutMask = mask_of(kOutWidth);

  // o_data for every i_data, taken verbatim from the RTL case statement.
  static constexpr int kTable[1 << kInWidth] = {10, 13, 0, 7, 9, 0, 14, 9, 6, 3, 3, 4, 15, 6, 5, 10, 1, 2, 13, 8, 12, 5, 7, 14, 11, 12, 4, 11, 2, 15, 8, 1, 13, 1, 6, 10, 4, 13, 9, 0, 8, 6, 15, 9, 3, 8, 0, 7, 11, 4, 1, 15, 2, 14, 12, 3, 5, 11, 10, 5, 14, 2, 7, 12};

  static std::uint64_t lookup(std::uint64_t i_data) {
    return static_cast<std::uint64_t>(
        kTable[i_data & mask_of(kInWidth)]);
  }
};

}  // namespace S3
}  // namespace cbb_sc
