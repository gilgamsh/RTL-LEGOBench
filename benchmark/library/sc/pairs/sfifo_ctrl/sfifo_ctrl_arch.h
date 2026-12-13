// SPDX-License-Identifier: MIT
#pragma once
#include "sfifo_ctrl_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::sfifo_ctrl {
using Input = std::array<uint64_t, 5>;
using Output = std::array<uint64_t, 12>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  unsigned size = 0, puts = 0, gets = 0;
  Output step(const Input &x) {
    Output y{};
    if (!x[0]) {
      size = puts = gets = 0;
    } else {
      bool push = x[1] && size < 4, pop = x[2] && size > 0;
      if (push) {
        ++size;
        ++puts;
      }
      if (pop) {
        --size;
        ++gets;
      }
    }
    y = {size == 4,
         (!x[0] ? 0u : unsigned(size > x[3])),
         size == 0,
         (!x[0] ? 1u : unsigned(size < x[4])),
         size,
         x[1] && size < 4,
         puts % 4,
         x[2] && size > 0,
         gets % 4,
         0,
         x[1] && size == 4,
         x[2] && size == 0};
    return y;
  }
};

} // namespace cbb_sc::sfifo_ctrl
