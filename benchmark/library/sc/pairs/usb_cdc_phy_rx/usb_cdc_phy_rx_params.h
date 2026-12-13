// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the usb_cdc_phy_rx
// pair. Source of truth: benchmark/library/rtl/usb_cdc_phy_rx.v (module phy_rx).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace usb_cdc_phy_rx {

// USB full-speed line states, as decoded by the RTL's `nrzi` comb block.
enum LineState : std::uint8_t { kSe0 = 0, kDj = 1, kDk = 2, kSe1 = 3 };

struct Params {
  // Harness parameter: clk_i cycles per USB bit (clk_gate_i is high once per
  // BIT_SAMPLES cycles). The RTL itself has no such parameter.
  static constexpr int kBitSamples = 4;
  // VALID_SAMPLES = BIT_SAMPLES/2: sample_clk fires when
  // sample_cnt_q == VALID_SAMPLES-1.
  static constexpr int kValidSamples = kBitSamples / 2;
  // CNT_WIDTH = ceil_log2((2**14+1)*12) = 18.
  static constexpr int kCntWidth = 18;
  static constexpr std::uint64_t kCntMask = (std::uint64_t{1} << kCntWidth) - 1;
  static constexpr std::uint64_t kSyncByte = 0x80;  // 00000001, LSB first
  // Attach timeline: ST_DETACHED needs cnt_q[17:16]==3 (196608 gated steps),
  // ST_ATTACHED then trips on cnt_q[9:8]==3, i.e. 767 more.
  static constexpr int kAttachGates = 197378;
};

}  // namespace usb_cdc_phy_rx
}  // namespace cbb_sc
