// SPDX-License-Identifier: MIT
//
// Parameterization shared by both companions of the rvx_mtimer pair.
// RTL module: rvx_mtimer (benchmark/library/rtl/rvx_mtimer.sv).
// There is no frozen contract for the RVX peripheral family; the RTL is the
// contract. The module has no parameters.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace rvx_mtimer {

struct Params {
  static constexpr int kAddressWidth = 5;
  static constexpr int kRegAddrWidth = 3;
  static constexpr std::uint64_t kDataMask = mask_of(32);
  // Register map (address = rw_address[4:2]).
  static constexpr std::uint64_t kRegCr = 0;
  static constexpr std::uint64_t kRegMtimeL = 1;
  static constexpr std::uint64_t kRegMtimeH = 2;
  static constexpr std::uint64_t kRegMtimecmpL = 3;
  static constexpr std::uint64_t kRegMtimecmpH = 4;
  static constexpr std::uint64_t kMtimecmpReset = mask_of(64);

  static std::uint64_t reg_address(std::uint64_t address) {
    return (address >> 2) & mask_of(kRegAddrWidth);
  }
  static bool aligned(std::uint64_t address) { return (address & 0x3u) == 0; }
  static bool word_strobe(std::uint64_t strobe) {
    return (strobe & mask_of(4)) == mask_of(4);
  }
};

}  // namespace rvx_mtimer
}  // namespace cbb_sc
