// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the fifo_memory pair.
// Source of truth: benchmark/library/contracts/async_fifo_compute_ram_application_0006.json
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace fifo_memory {

struct Params {
  static constexpr int kDataWidth = 32;
  static constexpr int kAddrWidth = 16;
  static constexpr int kDepth = 1 << kAddrWidth;
  static constexpr int kLatency = 1;
  static constexpr std::uint64_t kDataMask = mask_of(kDataWidth);
  static constexpr std::uint64_t kAddrMask = mask_of(kAddrWidth);
};

}  // namespace fifo_memory
}  // namespace cbb_sc
