// SPDX-License-Identifier: MIT
#pragma once
#include "tiny_sfifo_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::tiny_sfifo {
using Input = std::array<uint64_t, 6>;
using Output = std::array<uint64_t, 10>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  std::deque<uint64_t> fifo;
  bool valid = false;
  uint64_t data = 0;
  Output step(const Input &x) {
    Output y{};
    bool pop = (!valid || x[3]) && !fifo.empty(),
         push = x[1] && fifo.size() < 4;
    if (!x[0]) {
      fifo.clear();
      valid = false;
      data = 0;
    } else {
      if (pop) {
        data = fifo.front();
        fifo.pop_front();
      }
      if (x[3] || (!valid && pop))
        valid = pop;
      if (push)
        fifo.push_back(x[2]);
    }
    auto n = fifo.size();
    y = {n == 4,
         (!x[0] ? 0u : unsigned(n > x[4])),
         data,
         !valid,
         (!x[0] ? 1u : unsigned(n < x[5])),
         n,
         valid,
         0,
         x[1] && n == 4,
         x[3] && !valid};
    return y;
  }
};

} // namespace cbb_sc::tiny_sfifo
