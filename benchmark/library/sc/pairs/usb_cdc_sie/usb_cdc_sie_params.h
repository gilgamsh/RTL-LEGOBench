// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the usb_cdc_sie pair.
// Source of truth: benchmark/library/rtl/usb_cdc_sie.v (module sie).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace usb_cdc_sie {

struct Params {
  static constexpr int kInCtrlMaxPacketSize = 8;
  static constexpr int kInBulkMaxPacketSize = 8;
  static constexpr int kInIntMaxPacketSize = 8;
  static constexpr int kInIsoMaxPacketSize = 8;
  // Harness parameter (shared with phy_rx/phy_tx): clk_i cycles per USB bit.
  static constexpr int kBitSamples = 4;
  // IN_WIDTH = ceil_log2(1 + max(IN_CTRL, IN_BULK, IN_INT, IN_ISO)) = 4.
  static constexpr int kInWidth = clog2(1 + 8);
  static constexpr std::uint64_t kInWidthMask = mask_of(kInWidth);

  // ---- USB PIDs (USB2.0 8.3.1) ----
  static constexpr std::uint64_t kPidReserved = 0x0;
  static constexpr std::uint64_t kPidOut = 0x1;
  static constexpr std::uint64_t kPidIn = 0x9;
  static constexpr std::uint64_t kPidSof = 0x5;
  static constexpr std::uint64_t kPidSetup = 0xD;
  static constexpr std::uint64_t kPidData0 = 0x3;
  static constexpr std::uint64_t kPidData1 = 0xB;
  static constexpr std::uint64_t kPidAck = 0x2;
  static constexpr std::uint64_t kPidNak = 0xA;
  static constexpr std::uint64_t kPidStall = 0xE;
};

}  // namespace usb_cdc_sie
}  // namespace cbb_sc
