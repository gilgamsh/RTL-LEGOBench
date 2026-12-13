// SPDX-License-Identifier: MIT
#pragma once
#include "spi_rw_reg_params.h"
#include <algorithm>
#include <array>
#include <deque>
namespace cbb_sc::spi_rw_reg {
using Input = std::array<uint64_t, 5>;
using Output = std::array<uint64_t, 7>;
// Transaction-level state and functional output, independent of cycle
// implementation.
struct Architecture {
  int elapsed = -1;
  bool queued = false, busy = false, oe = false, clocklevel = true,
       captured = false, done = false;
  unsigned shift = 0;
  Output step(const Input &x) {
    Output y{};
    if (!x[0]) {
      elapsed = -1;
      queued = busy = oe = captured = done = false;
      clocklevel = true;
      shift = 0;
    } else {
      bool nextqueue = x[2] && x[4] && !busy;
      bool nextbusy = x[4] || queued || elapsed >= 0;
      done = false;
      if (queued) {
        elapsed = 0;
        shift = x[3];
        oe = true;
        clocklevel = false;
      } else if (elapsed >= 0) {
        unsigned bit = elapsed / 4;
        unsigned phase = elapsed % 4;
        if (phase == 1) {
          captured = x[1];
          clocklevel = true;
        }
        if (phase == 3) {
          shift = ((shift << 1) | captured) & 255;
          if (bit == ((x[3] & 128) ? 3u : 7u))
            oe = false;
          if (bit == 7) {
            done = (x[3] & 128) != 0;
            elapsed = -1;
          } else
            clocklevel = false;
        }
        if (elapsed >= 0)
          ++elapsed;
      } else
        oe = false;
      queued = nextqueue;
      busy = nextbusy;
    }
    y = {elapsed < 0,
         clocklevel,
         (shift >> 7) & 1,
         oe,
         (x[3] & 240) | (shift & 15),
         done,
         busy};
    return y;
  }
};

} // namespace cbb_sc::spi_rw_reg
