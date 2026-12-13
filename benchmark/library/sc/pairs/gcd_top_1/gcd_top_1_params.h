// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the gcd_top_1 pair.
// Source of truth: benchmark/library/contracts/gcd_0007.json (parameter WIDTH,
// synchronous active-high reset, non-negative integer GCD with gcd(0,0)=0).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace gcd_top_1 {

struct Params {
  static constexpr int kWidth = 8;
  static constexpr int kStateBits = 2;
  static constexpr std::uint64_t kMask = mask_of(kWidth);
  // k_ff is [$clog2(WIDTH+1):0] wide in gcd_datapath_6.sv.
  static constexpr int kKWidth = clog2(kWidth + 1) + 1;
  static constexpr std::uint64_t kKMask = mask_of(kKWidth);
  // Enough cycles for the binary GCD on a WIDTH-bit operand pair.
  static constexpr int kMaxLatency = 4 * kWidth + 8;
};

// FSM states, mirroring gcd_controlpath_3.sv.
enum State : std::uint8_t { kS0 = 0, kS1 = 1, kS2 = 2, kS3 = 3 };

}  // namespace gcd_top_1
}  // namespace cbb_sc
