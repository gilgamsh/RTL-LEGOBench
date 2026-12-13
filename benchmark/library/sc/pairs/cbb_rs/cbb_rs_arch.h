// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_rs_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::cbb_rs {
using Input = std::array<uint64_t, 4>;
using Output = std::array<uint64_t, 3>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  bool occupied = false;
  uint64_t data = 0;
  Output step(const Input &x) {
    Output y{};
    bool capture = x[1] && !occupied && !x[3];
    if (!x[0])
      occupied = false;
    else if (capture) {
      data = x[2];
      occupied = true;
    } else if (occupied && x[3])
      occupied = false;
    y[0] = !occupied;
    y[1] = x[1] || occupied;
    y[2] = occupied ? data : x[2];
    return y;
  }
};

} // namespace cbb_sc::cbb_rs
