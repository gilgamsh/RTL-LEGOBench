// SPDX-License-Identifier: MIT
#pragma once
#include "meta_dff_wrap_params.h"
#include <systemc>
namespace cbb_sc::meta_dff_wrap {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<uint64_t> rst_n{"rst_n"};
  sc_core::sc_in<uint64_t> d{"d"};
  sc_core::sc_out<uint64_t> q{"q"};
  uint64_t ff[1] = {};
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk.pos() << rst_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << rst_n << d;
  }
  void tick() {
    if (!(clk.event() && clk.read()) && rst_n.read())
      return;
    if (!rst_n.read()) {
      for (auto &v : ff)
        v = 0;
    } else {
      for (int j = 0; j > 0; --j)
        ff[j] = ff[j - 1];
      ff[0] = d.read();
    }
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() { q = ff[0]; }
};
} // namespace cbb_sc::meta_dff_wrap
