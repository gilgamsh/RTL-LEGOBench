// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the sync_fifo pair.
// Source of truth: benchmark/library/contracts/async_fifo_compute_ram_application_0006.json
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace sync_fifo {

struct Params {
  static constexpr int kDepth = 8;
  static constexpr int kDataW = 8;
  static constexpr int kPtrW = clog2(kDepth);
  static constexpr std::uint64_t kDataMask = mask_of(kDataW);
  static constexpr std::uint64_t kIndexMask = mask_of(kPtrW);
  static constexpr std::uint64_t kPtrMask = mask_of(kPtrW + 1);
};

}  // namespace sync_fifo
}  // namespace cbb_sc
