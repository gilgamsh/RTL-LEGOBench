// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_cdc_dmux_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::cbb_cdc_dmux {
using Input = std::array<uint64_t, 6>;
using Output = std::array<uint64_t, 2>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  bool source = false;
  std::deque<bool> valid{false, false, false};
  bool pulse = false;
  uint64_t data = 0;
  bool prevs = false, prevd = false;
  Output step(const Input &x) {
    Output y{};
    bool se = x[0] && !prevs, de = x[1] && !prevd;
    prevs = x[0];
    prevd = x[1];
    bool old = source;
    if (!x[2])
      source = false;
    else if (se)
      source = x[4];
    if (!x[3]) {
      valid = {false, false, false};
      pulse = false;
      data = 0;
    } else if (de) {
      pulse = valid[1] && !valid[0];
      if (valid[1])
        data = x[5];
      valid.pop_front();
      valid.push_back(old);
    }
    y = {pulse, data};
    return y;
  }
};

} // namespace cbb_sc::cbb_cdc_dmux
