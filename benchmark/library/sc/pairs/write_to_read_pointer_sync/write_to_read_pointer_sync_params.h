// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the
// write_to_read_pointer_sync pair.
// Source of truth: benchmark/library/contracts/async_fifo_compute_ram_application_0006.json
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace write_to_read_pointer_sync {

struct Params {
  static constexpr int kAddrWidth = 4;
  static constexpr int kPtrWidth = kAddrWidth + 1;
  static constexpr int kLatency = 2;
  static constexpr std::uint64_t kPtrMask = mask_of(kPtrWidth);
};

}  // namespace write_to_read_pointer_sync
}  // namespace cbb_sc
