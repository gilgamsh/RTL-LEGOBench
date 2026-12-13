// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_cdc_pulse_params.h"
#include <systemc>
namespace cbb_sc::cbb_cdc_pulse {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<uint64_t> src_clk{"src_clk"};
  sc_core::sc_in<uint64_t> dst_clk{"dst_clk"};
  sc_core::sc_in<uint64_t> src_rstn{"src_rstn"};
  sc_core::sc_in<uint64_t> dst_rstn{"dst_rstn"};
  sc_core::sc_in<uint64_t> src_pulse{"src_pulse"};
  sc_core::sc_out<uint64_t> dst_pulse{"dst_pulse"};
  bool toggle = false, a = false, b = false, c = false;
  bool ps = false, pd = false;
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << src_clk << dst_clk << src_rstn << dst_rstn;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << src_clk << dst_clk << src_rstn << dst_rstn
              << src_pulse;
  }
  void tick() {
    bool se = src_clk.read() && !ps, de = dst_clk.read() && !pd;
    ps = src_clk.read();
    pd = dst_clk.read();
    bool old = toggle;
    if (!src_rstn.read())
      toggle = false;
    else if (se && src_pulse.read())
      toggle = !toggle;
    if (!dst_rstn.read())
      a = b = c = false;
    else if (de) {
      c = b;
      b = a;
      a = old;
    }
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() { dst_pulse = b ^ c; }
};
} // namespace cbb_sc::cbb_cdc_pulse
