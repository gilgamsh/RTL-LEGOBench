// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the edma_sec_checker
// pair. Source of truth: benchmark/library/rtl/edma_sec_checker.sv
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace edma_sec_checker {

struct Params {
  static constexpr int kAddrWidth = 32;
  static constexpr std::uint64_t kAddrMask = mask_of(kAddrWidth);
  static constexpr int kLatency = 1;
};

}  // namespace edma_sec_checker
}  // namespace cbb_sc
