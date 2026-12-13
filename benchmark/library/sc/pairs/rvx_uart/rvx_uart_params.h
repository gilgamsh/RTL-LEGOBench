// SPDX-License-Identifier: MIT
//
// Parameterization shared by both companions of the rvx_uart pair.
// RTL module: rvx_uart (benchmark/library/rtl/rvx_uart.sv).
// There is no frozen contract for the RVX peripheral family; the RTL is the
// contract. The baud divider is reduced so a whole frame fits in a short
// simulation; the logic is divider independent.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace rvx_uart {

struct Params {
  static constexpr int kClockFrequency = 500;
  static constexpr int kBaudRate = 100;
  static constexpr int kCyclesPerBaud = kClockFrequency / kBaudRate;  // 5
  static constexpr int kHalfBaud = kCyclesPerBaud / 2;
  static constexpr int kAddressWidth = 5;
  static constexpr int kDataWidth = 8;
  // Register map (byte addresses, no alignment gating).
  static constexpr std::uint64_t kRegWdata = 0x00;
  static constexpr std::uint64_t kRegRdata = 0x04;
  static constexpr std::uint64_t kRegReady = 0x08;
  static constexpr std::uint64_t kRegRxstatus = 0x0C;
};

}  // namespace rvx_uart
}  // namespace cbb_sc
