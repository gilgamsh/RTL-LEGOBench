// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the Data_Reduction pair.
// Source of truth: the frozen RTL defaults.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace Data_Reduction {

struct Params {
  static constexpr int kReductionOp = 0;
  static constexpr int kDataWidth = 4;
  static constexpr int kDataCount = 4;
  static constexpr int kTotalInputWidth = kDataWidth * kDataCount;
};

}  // namespace Data_Reduction
}  // namespace cbb_sc
