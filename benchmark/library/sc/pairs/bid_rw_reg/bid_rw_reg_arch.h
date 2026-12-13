// SPDX-License-Identifier: MIT
#pragma once
#include "bid_rw_reg_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::bid_rw_reg {
using Input = std::array<uint64_t, 7>;
using Output = std::array<uint64_t, 3>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  uint64_t value = 90;
  Output step(const Input &x) {
    Output y{};
    if (!x[0])
      value = 90;
    else if (x[1] && x[3])
      value = x[4];
    else if (x[5])
      value = x[6];
    y = {value, x[1] && x[3], x[1] && x[2]};
    return y;
  }
};

} // namespace cbb_sc::bid_rw_reg
