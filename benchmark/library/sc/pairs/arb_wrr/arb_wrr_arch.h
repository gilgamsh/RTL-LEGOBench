// SPDX-License-Identifier: MIT
#pragma once
#include "arb_wrr_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::arb_wrr {
using Input = std::array<uint64_t, 4>;
using Output = std::array<uint64_t, 3>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  unsigned credit[4] = {};
  unsigned last = 3;
  Output step(const Input &x) {
    Output y{};
    auto eligible = [&]() {
      unsigned m = 0;
      for (unsigned k = 0; k < 4; ++k)
        if (credit[k] && ((x[1] >> k) & 1))
          m |= 1u << k;
      return m;
    };
    auto pick = [&]() {
      unsigned m = eligible();
      if (m) {
        for (unsigned j = 1; j <= 4; ++j) {
          unsigned k = (last + j) % 4;
          if (m & (1u << k))
            return 1u << k;
        }
      }
      for (unsigned k = 0; k < 4; ++k)
        if (((x[1] >> k) & 1) && ((x[3] >> (2 * k)) & 3))
          return 1u << k;
      return 0u;
    };
    if (!x[0]) {
      for (auto &c : credit)
        c = 0;
      last = 3;
    } else if (x[2]) {
      unsigned g = pick();
      if (!eligible())
        for (unsigned k = 0; k < 4; ++k)
          credit[k] = (x[3] >> (2 * k)) & 3;
      for (unsigned k = 0; k < 4; ++k)
        if (g == (1u << k)) {
          credit[k] = (credit[k] - 1) & 3;
          last = k;
        }
    }
    for (unsigned k = 0; k < 4; ++k)
      if (((x[1] >> k) & 1) && ((x[3] >> (2 * k)) & 3))
        y[0] = 1;
    y[1] = pick();
    y[2] = 1u << last;
    return y;
  }
};

} // namespace cbb_sc::arb_wrr
