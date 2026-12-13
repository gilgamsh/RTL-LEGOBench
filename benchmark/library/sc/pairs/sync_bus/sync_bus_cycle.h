// SPDX-License-Identifier: MIT
#pragma once
#include "sync_bus_params.h"
#include <systemc>
namespace cbb_sc::sync_bus {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<uint64_t> clk_src{"clk_src"};
  sc_core::sc_in<uint64_t> clk_dst{"clk_dst"};
  sc_core::sc_in<uint64_t> rst_src_n{"rst_src_n"};
  sc_core::sc_in<uint64_t> rst_dst_n{"rst_dst_n"};
  sc_core::sc_in<uint64_t> src_vld{"src_vld"};
  sc_core::sc_in<uint64_t> dst_rdy{"dst_rdy"};
  sc_core::sc_in<uint64_t> src_data{"src_data"};
  sc_core::sc_out<uint64_t> src_rdy{"src_rdy"};
  sc_core::sc_out<uint64_t> dst_vld{"dst_vld"};
  sc_core::sc_out<uint64_t> dst_data{"dst_data"};
  bool st = false, dt = false, sa = false, sb = false, da = false, db = false,
       v = false;
  uint64_t hold = 0, data = 0;
  bool ps = false, pd = false;
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk_src << clk_dst << rst_src_n << rst_dst_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << clk_src << clk_dst << rst_src_n << rst_dst_n
              << src_vld << dst_rdy << src_data;
  }
  void tick() {
    bool se = clk_src.read() && !ps, de = clk_dst.read() && !pd;
    ps = clk_src.read();
    pd = clk_dst.read();
    bool ost = st, odt = dt;
    uint64_t oh = hold;
    bool ready = st == db, incoming = dt != sb;
    if (!rst_src_n.read()) {
      st = false;
      hold = 0;
      da = db = false;
    } else if (se) {
      db = da;
      da = odt;
      if (ready && src_vld.read()) {
        st = !st;
        hold = src_data.read();
      }
    }
    if (!rst_dst_n.read()) {
      dt = v = sa = sb = false;
      data = 0;
    } else if (de) {
      sb = sa;
      sa = ost;
      if (incoming && (!v || dst_rdy.read())) {
        v = true;
        dt = !dt;
        data = oh;
      } else if (v && dst_rdy.read())
        v = false;
    }
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() {
    src_rdy = st == db;
    dst_vld = v;
    dst_data = data;
  }
};
} // namespace cbb_sc::sync_bus
