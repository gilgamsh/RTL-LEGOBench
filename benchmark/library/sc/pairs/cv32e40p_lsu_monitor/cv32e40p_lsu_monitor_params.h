// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the
// cv32e40p_lsu_monitor pair. Source of truth:
// benchmark/library/rtl/cv32e40p_lsu_monitor.sv
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace cv32e40p_lsu_monitor {

struct Params {
  static constexpr int kCounterWidth = 16;
  static constexpr int kAtopWidth = 6;
  static constexpr std::uint64_t kCounterMask = mask_of(kCounterWidth);
  static constexpr std::uint64_t kAtopMask = mask_of(kAtopWidth);
  static constexpr int kLatency = 1;
};

}  // namespace cv32e40p_lsu_monitor
}  // namespace cbb_sc
