// SPDX-License-Identifier: MIT
#pragma once
#include "fifo_prefetch_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::fifo_prefetch {
using Input = std::array<uint64_t, 4>;
using Output = std::array<uint64_t, 6>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  std::deque<bool> valid{false, false};
  Output step(const Input &x) {
    Output y{};
    auto enable = [&]() {
      return x[2] || (!valid.back() && (valid.front() || !x[1]));
    };
    if (!x[0])
      valid = {false, false};
    else if (enable()) {
      valid.pop_back();
      valid.push_front(!x[1]);
    }
    bool ce = enable();
    y = {(!valid.back() || x[2]) && !x[1],
         !valid.back(),
         x[3],
         x[2] && !valid.back(),
         ce ? 3u : 0u,
         unsigned(valid[0]) + unsigned(valid[1])};
    return y;
  }
};

} // namespace cbb_sc::fifo_prefetch
