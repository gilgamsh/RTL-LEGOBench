// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_cdc_dmux_params.h"
#include <systemc>
namespace cbb_sc::cbb_cdc_dmux {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<uint64_t> src_clk{"src_clk"};
  sc_core::sc_in<uint64_t> dst_clk{"dst_clk"};
  sc_core::sc_in<uint64_t> src_rstn{"src_rstn"};
  sc_core::sc_in<uint64_t> dst_rstn{"dst_rstn"};
  sc_core::sc_in<uint64_t> src_vld{"src_vld"};
  sc_core::sc_in<uint64_t> src_data{"src_data"};
  sc_core::sc_out<uint64_t> dst_vld{"dst_vld"};
  sc_core::sc_out<uint64_t> dst_data{"dst_data"};
  bool s = false, a = false, b = false, c = false, v = false;
  uint64_t data = 0;
  bool ps = false, pd = false;
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << src_clk << dst_clk << src_rstn << dst_rstn;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << src_clk << dst_clk << src_rstn << dst_rstn
              << src_vld << src_data;
  }
  void tick() {
    bool se = src_clk.read() && !ps, de = dst_clk.read() && !pd;
    ps = src_clk.read();
    pd = dst_clk.read();
    bool old = s;
    if (!src_rstn.read())
      s = false;
    else if (se)
      s = src_vld.read();
    if (!dst_rstn.read()) {
      a = b = c = v = false;
      data = 0;
    } else if (de) {
      v = b && !c;
      if (b)
        data = src_data.read();
      c = b;
      b = a;
      a = old;
    }
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() {
    dst_vld = v;
    dst_data = data;
  }
};
} // namespace cbb_sc::cbb_cdc_dmux
