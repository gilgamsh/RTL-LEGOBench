// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the gcd_controlpath_3
// pair. Source of truth: benchmark/library/contracts/gcd_0007.json. The RTL
// module has no parameters; the state encoding below is the contract's FSM.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace gcd_controlpath_3 {

struct Params {
  static constexpr int kStateBits = 2;
  static constexpr std::uint64_t kStateMask = mask_of(kStateBits);
};

// FSM states, mirroring gcd_controlpath_3.sv.
enum State : std::uint8_t { kS0 = 0, kS1 = 1, kS2 = 2, kS3 = 3 };

}  // namespace gcd_controlpath_3
}  // namespace cbb_sc
