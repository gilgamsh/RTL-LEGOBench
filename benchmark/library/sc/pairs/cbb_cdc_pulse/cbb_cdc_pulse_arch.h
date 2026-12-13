// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_cdc_pulse_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::cbb_cdc_pulse {
using Input = std::array<uint64_t, 5>;
using Output = std::array<uint64_t, 1>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  unsigned toggles = 0;
  std::deque<unsigned> history{0, 0, 0};
  bool prevs = false, prevd = false;
  Output step(const Input &x) {
    Output y{};
    bool se = x[0] && !prevs, de = x[1] && !prevd;
    prevs = x[0];
    prevd = x[1];
    unsigned old = toggles & 1;
    if (!x[2])
      toggles = 0;
    else if (se && x[4])
      ++toggles;
    if (!x[3])
      history = {0, 0, 0};
    else if (de) {
      history.pop_front();
      history.push_back(old);
    }
    y[0] = history[1] != history[0];
    return y;
  }
};

} // namespace cbb_sc::cbb_cdc_pulse
