// SPDX-License-Identifier: MIT
#pragma once
#include "clk_div2_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::clk_div2 {
using Input = std::array<uint64_t, 1>;
using Output = std::array<uint64_t, 1>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  unsigned edges = 0;
  Output step(const Input &x) {
    Output y{};
    if (!x[0])
      edges = 0;
    else
      ++edges;
    y[0] = edges ? ((edges - 1) & 1) : 0;
    return y;
  }
};

} // namespace cbb_sc::clk_div2
