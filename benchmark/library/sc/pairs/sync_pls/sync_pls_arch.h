// SPDX-License-Identifier: MIT
#pragma once
#include "sync_pls_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::sync_pls {
using Input = std::array<uint64_t, 6>;
using Output = std::array<uint64_t, 2>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  unsigned sent = 0, acked = 0;
  std::deque<unsigned> forward{0, 0}, backward{0, 0};
  bool valid = false;
  uint64_t holding = 0, delivered = 0;
  bool prevs = false, prevd = false;
  Output step(const Input &x) {
    Output y{};
    bool se = x[0] && !prevs, de = x[1] && !prevd;
    prevs = x[0];
    prevd = x[1];
    unsigned oldsent = sent % 2, oldack = acked % 2;
    uint64_t oldhold = holding;
    bool ready = sent % 2 == backward.front(),
         incoming = acked % 2 != forward.front();
    if (!x[2]) {
      sent = 0;
      holding = 0;
      backward = {0, 0};
    } else if (se) {
      backward.pop_front();
      backward.push_back(oldack);
      if (ready && x[4]) {
        ++sent;
      }
    }
    if (!x[3]) {
      acked = 0;
      valid = false;
      delivered = 0;
      forward = {0, 0};
    } else if (de) {
      forward.pop_front();
      forward.push_back(oldsent);
      if (incoming && x[5])
        ++acked;
    }
    y[0] = sent % 2 == backward.front();
    y[1] = acked % 2 != forward.front();
    return y;
  }
};

} // namespace cbb_sc::sync_pls
