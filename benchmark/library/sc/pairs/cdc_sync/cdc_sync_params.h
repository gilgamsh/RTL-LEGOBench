// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the cdc_sync pair.
// Source of truth: benchmark/library/rtl/cdc_sync.sv (no contract file).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace cdc_sync {

struct Params {
  static constexpr int kStages = 2;
  static constexpr int kLatency = kStages;
};

}  // namespace cdc_sync
}  // namespace cbb_sc
