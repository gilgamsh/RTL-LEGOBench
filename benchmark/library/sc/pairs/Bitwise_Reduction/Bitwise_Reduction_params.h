// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the Bitwise_Reduction pair.
// Source of truth: the frozen RTL defaults.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace Bitwise_Reduction {

struct Params {
  static constexpr int kReductionOp = 0;
  static constexpr int kBitCount = 4;
};

}  // namespace Bitwise_Reduction
}  // namespace cbb_sc
