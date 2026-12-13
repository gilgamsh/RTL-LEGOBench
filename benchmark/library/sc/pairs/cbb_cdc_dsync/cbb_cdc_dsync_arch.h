// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_cdc_dsync_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::cbb_cdc_dsync {
using Input = std::array<uint64_t, 2>;
using Output = std::array<uint64_t, 1>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  std::deque<uint64_t> pipeline{0, 0};
  Output step(const Input &x) {
    Output y{};
    if (!x[0])
      pipeline = {0, 0};
    else {
      pipeline.pop_front();
      pipeline.push_back(x[1]);
    }
    y[0] = pipeline.front();
    return y;
  }
};

} // namespace cbb_sc::cbb_cdc_dsync
