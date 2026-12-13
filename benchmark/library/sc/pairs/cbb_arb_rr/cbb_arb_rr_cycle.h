// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_arb_rr_params.h"
#include <systemc>
namespace cbb_sc::cbb_arb_rr {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<uint64_t> rst_n{"rst_n"};
  sc_core::sc_in<uint64_t> upd{"upd"};
  sc_core::sc_in<uint64_t> req{"req"};
  sc_core::sc_out<uint64_t> grt{"grt"};
  unsigned mask = 0;
  unsigned select() {
    unsigned r = req.read();
    unsigned m = r & mask;
    return (m ? m : r) & (~(m ? m : r) + 1);
  }
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk.pos() << rst_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << rst_n << upd << req;
  }
  void tick() {
    if (!(clk.event() && clk.read()) && rst_n.read())
      return;
    if (!rst_n.read())
      mask = 0;
    else if (upd.read()) {
      unsigned g = select();
      mask = 0;
      unsigned rot = ((g << 1) | (g >> 3)) & 15;
      for (unsigned j = 0; j < 4; ++j)
        if (rot & ((1u << (j + 1)) - 1))
          mask |= 1u << j;
    }
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() { grt = select(); }
};
} // namespace cbb_sc::cbb_arb_rr
