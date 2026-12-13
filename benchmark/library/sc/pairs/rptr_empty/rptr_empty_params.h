// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the rptr_empty pair.
// Source of truth: benchmark/library/contracts/async_fifo_compute_ram_application_0006.json
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace rptr_empty {

struct Params {
  static constexpr int kAddrWidth = 4;
  static constexpr int kPtrWidth = kAddrWidth + 1;
  static constexpr std::uint64_t kPtrMask = mask_of(kPtrWidth);
  static constexpr std::uint64_t kAddrMask = mask_of(kAddrWidth);
};

// bin -> gray, the RTL's (bin >> 1) ^ bin.
constexpr std::uint64_t bin_to_gray(std::uint64_t bin) { return (bin >> 1) ^ bin; }

}  // namespace rptr_empty
}  // namespace cbb_sc
