// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the gcd_top_2 pair.
// Source of truth: benchmark/library/contracts/gcd_0007.json (parameter WIDTH,
// synchronous active-high reset, non-negative integer GCD with gcd(0,0)=0).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace gcd_top_2 {

struct Params {
  static constexpr int kWidth = 8;
  static constexpr int kStateBits = 2;
  static constexpr std::uint64_t kMask = mask_of(kWidth);
  // Subtractive Euclid needs up to one step per decrement of the larger
  // operand, so the worst case for WIDTH=8 is 255 iterations.
  static constexpr int kMaxLatency = (1 << kWidth) + 8;
};

// FSM states, mirroring gcd_controlpath_4.sv.
enum State : std::uint8_t { kS0 = 0, kS1 = 1, kS2 = 2, kS3 = 3 };

}  // namespace gcd_top_2
}  // namespace cbb_sc
