// SPDX-License-Identifier: MIT
#pragma once
#include "sync_req_params.h"
#include <systemc>
namespace cbb_sc::sync_req {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<uint64_t> clk_src{"clk_src"};
  sc_core::sc_in<uint64_t> clk_dst{"clk_dst"};
  sc_core::sc_in<uint64_t> rst_src_n{"rst_src_n"};
  sc_core::sc_in<uint64_t> rst_dst_n{"rst_dst_n"};
  sc_core::sc_in<uint64_t> src_req{"src_req"};
  sc_core::sc_in<uint64_t> src_info{"src_info"};
  sc_core::sc_in<uint64_t> src_nfr{"src_nfr"};
  sc_core::sc_in<uint64_t> dst_ack{"dst_ack"};
  sc_core::sc_in<uint64_t> dst_resp{"dst_resp"};
  sc_core::sc_out<uint64_t> src_ack{"src_ack"};
  sc_core::sc_out<uint64_t> src_resp{"src_resp"};
  sc_core::sc_out<uint64_t> dst_req{"dst_req"};
  sc_core::sc_out<uint64_t> dst_info{"dst_info"};
  sc_core::sc_out<uint64_t> dst_nfr{"dst_nfr"};
  bool st = false, dt = false, sa = false, sb = false, da = false, db = false,
       busy = false, done = false, nfr = false, dr = false, dn = false;
  uint64_t info = 0, heldresp = 0, result = 0, di = 0;
  bool ps = false, pd = false;
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk_src << clk_dst << rst_src_n << rst_dst_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << clk_src << clk_dst << rst_src_n << rst_dst_n
              << src_req << src_info << src_nfr << dst_ack << dst_resp;
  }
  void tick() {
    bool se = clk_src.read() && !ps, de = clk_dst.read() && !pd;
    ps = clk_src.read();
    pd = clk_dst.read();
    bool ost = st, odt = dt, on = nfr;
    uint64_t oi = info, orr = heldresp;
    bool start = src_req.read() && !busy && !done, idone = (st == db) && busy,
         dstart = (dt != sb) && !dr, dend = dr && dst_ack.read();
    if (!rst_src_n.read()) {
      st = da = db = busy = done = nfr = false;
      info = result = 0;
    } else if (se) {
      db = da;
      da = odt;
      if (start) {
        st = !st;
        busy = true;
        info = src_info.read();
        nfr = src_nfr.read();
      } else if (idone)
        busy = false;
      done = idone && on;
      if (done)
        result = orr;
    }
    if (!rst_dst_n.read()) {
      dt = sa = sb = dr = dn = false;
      di = heldresp = 0;
    } else if (de) {
      sb = sa;
      sa = ost;
      if (dstart) {
        dr = true;
        di = oi;
        dn = on;
      } else if (dend) {
        dr = false;
        dt = !dt;
      }
      if (dend)
        heldresp = dst_resp.read();
    }
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() {
    src_ack = ((st == db) && busy && !nfr) || done;
    src_resp = result;
    dst_req = dr;
    dst_info = di;
    dst_nfr = dn;
  }
};
} // namespace cbb_sc::sync_req
