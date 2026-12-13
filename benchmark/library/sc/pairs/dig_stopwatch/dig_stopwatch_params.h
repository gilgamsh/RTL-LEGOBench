// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the dig_stopwatch
// pair. Source of truth: benchmark/library/contracts/digital_stopwatch_0001.json.
// The RTL module has no parameters.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace dig_stopwatch {

struct Params {
  static constexpr std::uint64_t kSecondsMax = 59;
  static constexpr std::uint64_t kMinutesMax = 59;
  static constexpr int kFieldWidth = 6;
  static constexpr std::uint64_t kFieldMask = mask_of(kFieldWidth);
  // 0:00:00 -> 1:00:00 takes 3600 ticks.
  static constexpr int kTicksToTerminal = 3600;
};

}  // namespace dig_stopwatch
}  // namespace cbb_sc
