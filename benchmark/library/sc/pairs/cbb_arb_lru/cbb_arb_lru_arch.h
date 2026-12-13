// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_arb_lru_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::cbb_arb_lru {
using Input = std::array<uint64_t, 3>;
using Output = std::array<uint64_t, 1>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  std::deque<unsigned> order{0, 1, 2, 3};
  Output step(const Input &x) {
    Output y{};
    auto pick = [&]() {
      for (auto k : order)
        if ((x[2] >> k) & 1)
          return 1u << k;
      return 0u;
    };
    if (!x[0])
      order = {0, 1, 2, 3};
    else if (x[1]) {
      auto g = pick();
      if (g) {
        auto it = std::find_if(order.begin(), order.end(),
                               [&](unsigned k) { return g == (1u << k); });
        unsigned k = *it;
        order.erase(it);
        order.push_back(k);
      }
    }
    y[0] = pick();
    return y;
  }
};

} // namespace cbb_sc::cbb_arb_lru
