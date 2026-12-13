// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_arb_wrap_params.h"
#include <systemc>
namespace cbb_sc::cbb_arb_wrap {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<uint64_t> rst_n{"rst_n"};
  sc_core::sc_in<uint64_t> upd{"upd"};
  sc_core::sc_in<uint64_t> req{"req"};
  sc_core::sc_in<uint64_t> qos{"qos"};
  sc_core::sc_out<uint64_t> grt{"grt"};
  unsigned mask = 0;
  unsigned choose() {
    unsigned levels[4] = {};
    for (unsigned j = 0; j < 4; ++j)
      if ((req.read() >> j) & 1)
        levels[(qos.read() >> (2 * j)) & 3] |= 1u << j;
    unsigned r = 0;
    for (unsigned j = 0; j < 4; ++j)
      if (levels[j])
        r = levels[j];
    unsigned m = r & mask;
    unsigned a = m ? m : r;
    return a & (~a + 1);
  }
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk.pos() << rst_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << rst_n << upd << req << qos;
  }
  void tick() {
    if (!(clk.event() && clk.read()) && rst_n.read())
      return;
    if (!rst_n.read())
      mask = 0;
    else if (upd.read()) {
      unsigned g = choose();
      unsigned rot = ((g << 1) | (g >> 3)) & 15;
      mask = 0;
      for (unsigned j = 0; j < 4; ++j)
        if (rot & ((1u << (j + 1)) - 1))
          mask |= 1u << j;
    }
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() { grt = choose(); }
};
} // namespace cbb_sc::cbb_arb_wrap
