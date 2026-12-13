// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_arbmux_params.h"
#include <systemc>
namespace cbb_sc::cbb_arbmux {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<uint64_t> rst_n{"rst_n"};
  sc_core::sc_in<uint64_t> vld_s{"vld_s"};
  sc_core::sc_in<uint64_t> pld_s{"pld_s"};
  sc_core::sc_in<uint64_t> qos_s{"qos_s"};
  sc_core::sc_in<uint64_t> rdy_m{"rdy_m"};
  sc_core::sc_out<uint64_t> rdy_s{"rdy_s"};
  sc_core::sc_out<uint64_t> vld_m{"vld_m"};
  sc_core::sc_out<uint64_t> pld_m{"pld_m"};
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk.pos() << rst_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << rst_n << vld_s << pld_s << qos_s << rdy_m;
  }
  void tick() {
    if (!(clk.event() && clk.read()) && rst_n.read())
      return;
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() {
    unsigned g = 0;
    for (int j = 3; j >= 0; --j)
      if ((vld_s.read() >> j) & 1)
        g = 1u << j;
    unsigned p = 0;
    for (unsigned j = 0; j < 4; ++j)
      if (g & (1u << j))
        p |= (pld_s.read() >> (2 * j)) & 3;
    rdy_s = rdy_m.read() ? g : 0;
    vld_m = g != 0;
    pld_m = p;
  }
};
} // namespace cbb_sc::cbb_arbmux
