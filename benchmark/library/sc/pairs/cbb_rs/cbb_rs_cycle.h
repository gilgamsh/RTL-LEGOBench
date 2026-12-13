// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_rs_params.h"
#include <systemc>
namespace cbb_sc::cbb_rs {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<uint64_t> rst_n{"rst_n"};
  sc_core::sc_in<uint64_t> vld_s{"vld_s"};
  sc_core::sc_in<uint64_t> pld_s{"pld_s"};
  sc_core::sc_in<uint64_t> rdy_m{"rdy_m"};
  sc_core::sc_out<uint64_t> rdy_s{"rdy_s"};
  sc_core::sc_out<uint64_t> vld_m{"vld_m"};
  sc_core::sc_out<uint64_t> pld_m{"pld_m"};
  bool valid = false;
  uint64_t data = 0;
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk.pos() << rst_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << rst_n << vld_s << pld_s << rdy_m;
  }
  void tick() {
    if (!(clk.event() && clk.read()) && rst_n.read())
      return;
    bool set = vld_s.read() && !valid && !rdy_m.read();
    bool clr = valid && rdy_m.read();
    if (set && clk.event() && clk.read())
      data = pld_s.read();
    if (!rst_n.read())
      valid = false;
    else if (set || clr)
      valid = set;
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() {
    rdy_s = !valid;
    vld_m = vld_s.read() || valid;
    pld_m = valid ? data : pld_s.read();
  }
};
} // namespace cbb_sc::cbb_rs
