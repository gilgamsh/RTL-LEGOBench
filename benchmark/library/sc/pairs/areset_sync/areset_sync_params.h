// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the areset_sync pair.
// Source of truth: benchmark/library/rtl/areset_sync.sv (no contract file).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace areset_sync {

struct Params {
  static constexpr int kStages = 2;
  static constexpr int kRstPol = 0;
  static constexpr int kLatency = kStages;
};

}  // namespace areset_sync
}  // namespace cbb_sc
