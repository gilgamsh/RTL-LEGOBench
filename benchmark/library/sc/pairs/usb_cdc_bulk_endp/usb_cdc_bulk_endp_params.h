// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the usb_cdc_bulk_endp
// pair. Source of truth: benchmark/library/rtl/usb_cdc_bulk_endp.v (module bulk_endp).
//
// USE_APP_CLK is pinned to 0, so the endpoint's app_rstn is tied low and both
// sub-FIFOs run their `u_sync_data` generate branch: single clock (clk_i), with
// rstn = rstn_i & ~bus_reset_i.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "../usb_cdc_in_fifo/usb_cdc_in_fifo_params.h"
#include "../usb_cdc_out_fifo/usb_cdc_out_fifo_params.h"

namespace cbb_sc {
namespace usb_cdc_bulk_endp {

struct Params {
  static constexpr int kInBulkMaxPacketSize = 8;
  static constexpr int kOutBulkMaxPacketSize = 8;
  static constexpr int kUseAppClk = 0;
  static constexpr int kAppClkFreq = 12;
};

}  // namespace usb_cdc_bulk_endp
}  // namespace cbb_sc
