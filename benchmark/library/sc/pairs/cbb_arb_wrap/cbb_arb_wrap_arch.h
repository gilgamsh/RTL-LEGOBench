// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_arb_wrap_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::cbb_arb_wrap {
using Input = std::array<uint64_t, 4>;
using Output = std::array<uint64_t, 1>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  unsigned cursor = 0;
  Output step(const Input &x) {
    Output y{};
    unsigned best = 0, eligible = 0;
    for (unsigned k = 0; k < 4; ++k)
      if ((x[2] >> k) & 1)
        best = std::max(best, unsigned((x[3] >> (2 * k)) & 3));
    for (unsigned k = 0; k < 4; ++k)
      if (((x[2] >> k) & 1) && ((x[3] >> (2 * k)) & 3) == best)
        eligible |= 1u << k;
    auto pick = [&]() {
      for (unsigned j = 0; j < 4; ++j) {
        unsigned k = (cursor + j) % 4;
        if ((eligible >> k) & 1)
          return 1u << k;
      }
      return 0u;
    };
    if (!x[0])
      cursor = 0;
    else if (x[1]) {
      unsigned g = pick();
      cursor = 0;
      for (unsigned k = 0; k < 4; ++k)
        if (g == (1u << k))
          cursor = (k + 1) % 4;
    }
    y[0] = pick();
    return y;
  }
};

} // namespace cbb_sc::cbb_arb_wrap
