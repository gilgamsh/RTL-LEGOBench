// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the usb_cdc_phy_tx
// pair. Source of truth: benchmark/library/rtl/usb_cdc_phy_tx.v (module phy_tx).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace usb_cdc_phy_tx {

struct Params {
  // Harness parameter: clk_i cycles per USB bit (clk_gate_i is high once per
  // BIT_SAMPLES cycles). The RTL itself has no such parameter.
  static constexpr int kBitSamples = 4;
  static constexpr std::uint64_t kSyncByte = 0x80;   // USB sync pattern 00000001
  static constexpr std::uint64_t kEopByte = 0xF9;
  static constexpr int kEopBits = 4;
};

}  // namespace usb_cdc_phy_tx
}  // namespace cbb_sc
