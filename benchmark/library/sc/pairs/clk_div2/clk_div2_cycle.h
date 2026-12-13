// SPDX-License-Identifier: MIT
#pragma once
#include "clk_div2_params.h"
#include <systemc>
namespace cbb_sc::clk_div2 {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<uint64_t> rst_n{"rst_n"};
  sc_core::sc_out<uint64_t> clk_0p5x{"clk_0p5x"};
  bool q = false, r = false;
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk.pos() << rst_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << rst_n;
  }
  void tick() {
    if (!(clk.event() && clk.read()) && rst_n.read())
      return;
    if (!rst_n.read()) {
      q = false;
      r = false;
    } else {
      r = q;
      q = !q;
    }
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() { clk_0p5x = r; }
};
} // namespace cbb_sc::clk_div2
