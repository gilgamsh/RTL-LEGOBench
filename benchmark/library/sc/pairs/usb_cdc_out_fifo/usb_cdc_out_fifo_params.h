// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the usb_cdc_out_fifo
// pair. Source of truth: benchmark/library/rtl/usb_cdc_out_fifo.v (module out_fifo).
//
// USE_APP_CLK is pinned to 0, i.e. the `u_sync_data` generate branch: the app
// side is clocked by clk_i, so the pair is single-clock and app_clk_i /
// app_rstn_i are unused.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace usb_cdc_out_fifo {

struct Params {
  static constexpr int kOutMaxPacketSize = 8;
  static constexpr int kUseAppClk = 0;
  static constexpr int kAppClkFreq = 12;
  // the contents of the last addressed byte is meaningless
  static constexpr int kOutLength = kOutMaxPacketSize + 1;
  static constexpr int kPtrW = clog2(kOutLength);  // 4
  static constexpr std::uint64_t kPtrMask = mask_of(kPtrW);
  static constexpr std::uint64_t kDataMask = 0xFF;
};

}  // namespace usb_cdc_out_fifo
}  // namespace cbb_sc
