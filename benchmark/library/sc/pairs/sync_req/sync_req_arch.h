// SPDX-License-Identifier: MIT
#pragma once
#include "sync_req_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::sync_req {
using Input = std::array<uint64_t, 9>;
using Output = std::array<uint64_t, 5>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  unsigned sent = 0, completed = 0, phase = 0;
  std::deque<unsigned> forward{0, 0}, backward{0, 0};
  bool need = false, requested = false, dneed = false;
  uint64_t info = 0, response = 0, dinfo = 0, result = 0;
  bool prevs = false, prevd = false;
  Output step(const Input &x) {
    Output y{};
    bool se = x[0] && !prevs, de = x[1] && !prevd;
    prevs = x[0];
    prevd = x[1];
    unsigned os = sent % 2, od = completed % 2;
    uint64_t oi = info, orr = response;
    bool on = need;
    if (!x[2]) {
      sent = phase = 0;
      need = false;
      info = result = 0;
      backward = {0, 0};
    } else if (se) {
      if (phase == 0 && x[4]) {
        ++sent;
        phase = 1;
        info = x[5];
        need = x[6];
      } else if (phase == 1 && sent % 2 == backward.front()) {
        phase = need ? 2 : 0;
        if (need)
          result = orr;
      } else if (phase == 2)
        phase = 0;
      backward.pop_front();
      backward.push_back(od);
    }
    if (!x[3]) {
      completed = 0;
      requested = dneed = false;
      dinfo = response = 0;
      forward = {0, 0};
    } else if (de) {
      if (!requested && completed % 2 != forward.front()) {
        requested = true;
        dinfo = oi;
        dneed = on;
      } else if (requested && x[7]) {
        requested = false;
        ++completed;
        response = x[8];
      }
      forward.pop_front();
      forward.push_back(os);
    }
    y = {phase == 2 || (phase == 1 && !need && sent % 2 == backward.front()),
         result, requested, dinfo, dneed};
    return y;
  }
};

} // namespace cbb_sc::sync_req
