// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the gcd_datapath_6
// pair. Source of truth: benchmark/library/contracts/gcd_0007.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace gcd_datapath_6 {

struct Params {
  static constexpr int kWidth = 8;
  static constexpr int kStateBits = 2;
  static constexpr std::uint64_t kMask = mask_of(kWidth);
  // k_ff is [$clog2(WIDTH+1):0] wide in gcd_datapath_6.sv.
  static constexpr int kKWidth = clog2(kWidth + 1) + 1;
  static constexpr std::uint64_t kKMask = mask_of(kKWidth);
};

// FSM states, mirroring gcd_datapath_6.sv.
enum State : std::uint8_t { kS0 = 0, kS1 = 1, kS2 = 2, kS3 = 3 };

}  // namespace gcd_datapath_6
}  // namespace cbb_sc
