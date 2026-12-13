// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_arbmux_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::cbb_arbmux {
using Input = std::array<uint64_t, 5>;
using Output = std::array<uint64_t, 3>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  Output step(const Input &x) {
    Output y{};
    unsigned g = x[1] & (~x[1] + 1);
    y[0] = x[4] ? g : 0;
    y[1] = g != 0;
    for (unsigned j = 0; j < 4; ++j)
      if (g == (1u << j))
        y[2] = (x[2] >> (2 * j)) & 3;
    return y;
  }
};

} // namespace cbb_sc::cbb_arbmux
