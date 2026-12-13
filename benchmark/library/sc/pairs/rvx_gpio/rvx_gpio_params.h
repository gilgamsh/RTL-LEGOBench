// SPDX-License-Identifier: MIT
//
// Parameterization shared by both companions of the rvx_gpio pair.
// RTL module: rvx_gpio (benchmark/library/rtl/rvx_gpio.sv).
// There is no frozen contract for the RVX peripheral family; the RTL is the
// contract.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace rvx_gpio {

struct Params {
  static constexpr int kGpioWidth = 8;
  static constexpr std::uint64_t kGpioMask = mask_of(kGpioWidth);
  static constexpr int kAddressWidth = 5;   // rw_address[4:0]
  static constexpr int kRegAddrWidth = 3;
  static constexpr std::uint64_t kDataMask = mask_of(32);
  // Register map (address = rw_address[4:2]).
  static constexpr std::uint64_t kRegIn = 0;
  static constexpr std::uint64_t kRegOe = 1;
  static constexpr std::uint64_t kRegOut = 2;
  static constexpr std::uint64_t kRegClr = 3;
  static constexpr std::uint64_t kRegSet = 4;

  static std::uint64_t reg_address(std::uint64_t address) {
    return (address >> 2) & mask_of(kRegAddrWidth);
  }
  static bool aligned(std::uint64_t address) { return (address & 0x3u) == 0; }
  static bool word_strobe(std::uint64_t strobe) {
    return (strobe & mask_of(4)) == mask_of(4);
  }
};

}  // namespace rvx_gpio
}  // namespace cbb_sc
