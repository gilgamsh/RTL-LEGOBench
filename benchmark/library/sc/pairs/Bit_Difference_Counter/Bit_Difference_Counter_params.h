// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the Bit_Difference_Counter pair.
// Source of truth: the frozen RTL defaults.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace Bit_Difference_Counter {

struct Params {
  static constexpr int kBitWidth = 3;
  static constexpr int kCountWidth = clog2(kBitWidth + 1);
};

}  // namespace Bit_Difference_Counter
}  // namespace cbb_sc
