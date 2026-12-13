// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the prbs_gen_check
// pair. Source of truth: benchmark/library/contracts/prbs_0001.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace prbs_gen_check {

// CHECK_MODE is a compile-time parameter of the frozen RTL, so it is a template
// parameter here: the pair verifies both settings.
template <int Mode>
struct ParamsT {
  static constexpr int kCheckMode = Mode;
  static constexpr int kPolyLength = 31;
  static constexpr int kPolyTap = 3;
  static constexpr int kWidth = 16;
  static constexpr int kFeedbackBit = kPolyLength - kPolyTap;  // 28
  static constexpr std::uint64_t kWidthMask = mask_of(kWidth);
  static constexpr std::uint64_t kStateMask = mask_of(kPolyLength);
  static constexpr int kLatency = 1;
};

using Params = ParamsT<0>;

}  // namespace prbs_gen_check
}  // namespace cbb_sc
