// SPDX-License-Identifier: MIT
#pragma once
#include "meta_dff_wrap_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::meta_dff_wrap {
using Input = std::array<uint64_t, 2>;
using Output = std::array<uint64_t, 1>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  std::deque<uint64_t> history = std::deque<uint64_t>(1, 0);
  Output step(const Input &x) {
    Output y{};
    if (!x[0])
      history.assign(1, 0);
    else {
      history.pop_front();
      history.push_back(x[1]);
    }
    y[0] = history.front();
    return y;
  }
};

} // namespace cbb_sc::meta_dff_wrap
