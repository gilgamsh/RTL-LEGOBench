// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_idpool_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::cbb_idpool {
using Input = std::array<uint64_t, 4>;
using Output = std::array<uint64_t, 2>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  std::array<bool, 4> used{};
  Output step(const Input &x) {
    Output y{};
    unsigned id = 0;
    for (unsigned j = 0; j < 4; ++j)
      if (!used[j]) {
        id = j;
        break;
      }
    if (!x[0])
      used.fill(false);
    else {
      if (x[2])
        used[x[3]] = false;
      if (x[1])
        used[id] = true;
    }
    y[0] = std::find(used.begin(), used.end(), false) != used.end();
    for (unsigned j = 0; j < 4; ++j)
      if (!used[j]) {
        y[1] = j;
        break;
      }
    return y;
  }
};

} // namespace cbb_sc::cbb_idpool
