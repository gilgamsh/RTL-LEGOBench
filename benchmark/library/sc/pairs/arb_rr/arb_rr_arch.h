// SPDX-License-Identifier: MIT
#pragma once
#include "arb_rr_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::arb_rr {
using Input = std::array<uint64_t, 3>;
using Output = std::array<uint64_t, 3>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  unsigned next = 0, last = 3;
  Output step(const Input &x) {
    Output y{};
    auto pick = [&]() {
      for (unsigned j = 0; j < 4; ++j) {
        unsigned k = (next + j) % 4;
        if ((x[2] >> k) & 1)
          return 1u << k;
      }
      return 0u;
    };
    if (!x[0]) {
      next = 0;
      last = 3;
    } else if (x[1]) {
      auto g = pick();
      if (g) {
        unsigned k = 0;
        while ((1u << k) != g)
          ++k;
        last = k;
        next = (k + 1) % 4;
      } else
        next = 0;
    }
    y[0] = pick();
    y[1] = x[2] != 0;
    y[2] = 1u << last;
    return y;
  }
};

} // namespace cbb_sc::arb_rr
