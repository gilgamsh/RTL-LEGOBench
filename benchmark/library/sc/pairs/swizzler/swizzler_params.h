// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the swizzler pair.
// Source of truth: benchmark/library/contracts/swizzler_0005.json.
// Any change here must be mirrored in tb_swizzler_cosim.sv and the pair
// manifest, and the co-simulation must be re-run.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace swizzler {

struct Params {
  static constexpr int kNumLanes = 4;
  static constexpr int kDataWidth = 8;
  static constexpr int kRegisterOutput = 1;
  static constexpr int kEnableParityCheck = 1;
  static constexpr int kOpModeWidth = 2;
  static constexpr int kSwizzleMapWidth = clog2(kNumLanes) + 1;
  static constexpr int kDataBits = kNumLanes * kDataWidth;
  static constexpr int kMapBits = kNumLanes * kSwizzleMapWidth;
  // Contract latency table: REGISTER_OUTPUT=0 -> 2, REGISTER_OUTPUT=1 -> 3.
  static constexpr int kLatency = kRegisterOutput ? 3 : 2;
  static constexpr std::uint64_t kLaneMask = mask_of(kDataWidth);
  static constexpr std::uint64_t kMapMask = mask_of(kSwizzleMapWidth);
  static constexpr std::uint64_t kIndexMask = mask_of(clog2(kNumLanes));
};

}  // namespace swizzler
}  // namespace cbb_sc
