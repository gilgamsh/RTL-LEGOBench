// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the phase_rotation
// pair.  Source of truth: benchmark/library/contracts/phase_rotation_0010.json
// and the frozen RTL defaults in benchmark/library/rtl/phase_rotation.sv.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace phase_rotation {

struct Params {
  static constexpr int kInDataWidth = 8;
  static constexpr int kCosWidth = 8;
  static constexpr int kMultWidth = kInDataWidth + kCosWidth;
  static constexpr int kSumWidth = kMultWidth + 1;
  static constexpr int kOutDataWidth = kSumWidth;
  // RTL: inputs are registered once, outputs are combinational off those regs.
  static constexpr int kLatency = 1;
};

}  // namespace phase_rotation
}  // namespace cbb_sc
