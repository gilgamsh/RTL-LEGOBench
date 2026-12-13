// SPDX-License-Identifier: MIT
#pragma once
#include "tiny_afifo_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::tiny_afifo {
using Input = std::array<uint64_t, 9>;
using Output = std::array<uint64_t, 12>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  unsigned puts = 0, gets = 0, wcount = 0, rcount = 0;
  std::deque<unsigned> observed_puts{0, 0}, observed_gets{0, 0};
  bool full = false, empty = true, af = false, ae = true, valid = false;
  std::deque<uint64_t> contents;
  uint64_t data = 0;
  bool prevs = false, prevd = false;
  Output step(const Input &x) {
    Output y{};
    bool se = x[0] && !prevs, de = x[1] && !prevd;
    prevs = x[0];
    prevd = x[1];
    unsigned op = puts, og = gets;
    bool push = x[4] && !full, pop = (!valid || x[5]) && !empty;
    uint64_t rd = contents.empty() ? 0 : contents.front();
    if (de && pop && !contents.empty())
      contents.pop_front();
    if (se && push)
      contents.push_back(x[8]);
    if (!x[2]) {
      puts = wcount = 0;
      full = af = false;
      observed_gets = {0, 0};
      contents.clear();
    } else if (se) {
      puts += push;
      wcount = puts - observed_gets.front();
      full = wcount >= 4;
      af = wcount > x[6];
      observed_gets.pop_front();
      observed_gets.push_back(og);
    }
    if (!x[3]) {
      gets = rcount = 0;
      empty = ae = true;
      observed_puts = {0, 0};
      valid = false;
      data = 0;
    } else if (de) {
      if (pop)
        data = rd;
      if (x[5] || (!valid && !empty))
        valid = !empty;
      gets += pop;
      rcount = observed_puts.front() - gets;
      empty = rcount == 0;
      ae = rcount < x[7];
      observed_puts.pop_front();
      observed_puts.push_back(op);
    }
    y = {full,   af, wcount,         0,    x[4] && full, !valid, ae,
         rcount, 0,  x[5] && !valid, data, valid};
    return y;
  }
};

} // namespace cbb_sc::tiny_afifo
