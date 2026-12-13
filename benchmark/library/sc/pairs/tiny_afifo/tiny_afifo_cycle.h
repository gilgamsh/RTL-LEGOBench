// SPDX-License-Identifier: MIT
#pragma once
#include "tiny_afifo_params.h"
#include <systemc>
namespace cbb_sc::tiny_afifo {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<uint64_t> clk_wr{"clk_wr"};
  sc_core::sc_in<uint64_t> clk_rd{"clk_rd"};
  sc_core::sc_in<uint64_t> rst_wr_n{"rst_wr_n"};
  sc_core::sc_in<uint64_t> rst_rd_n{"rst_rd_n"};
  sc_core::sc_in<uint64_t> fifo_wen{"fifo_wen"};
  sc_core::sc_in<uint64_t> fifo_ren{"fifo_ren"};
  sc_core::sc_in<uint64_t> cfg_fifo_afull_th{"cfg_fifo_afull_th"};
  sc_core::sc_in<uint64_t> cfg_fifo_aempty_th{"cfg_fifo_aempty_th"};
  sc_core::sc_in<uint64_t> fifo_wdata{"fifo_wdata"};
  sc_core::sc_out<uint64_t> fifo_full{"fifo_full"};
  sc_core::sc_out<uint64_t> fifo_afull{"fifo_afull"};
  sc_core::sc_out<uint64_t> fifo_wcnt{"fifo_wcnt"};
  sc_core::sc_out<uint64_t> err_fifo_wilf{"err_fifo_wilf"};
  sc_core::sc_out<uint64_t> err_fifo_wof{"err_fifo_wof"};
  sc_core::sc_out<uint64_t> fifo_empty{"fifo_empty"};
  sc_core::sc_out<uint64_t> fifo_aempty{"fifo_aempty"};
  sc_core::sc_out<uint64_t> fifo_rcnt{"fifo_rcnt"};
  sc_core::sc_out<uint64_t> err_fifo_rilf{"err_fifo_rilf"};
  sc_core::sc_out<uint64_t> err_fifo_ruf{"err_fifo_ruf"};
  sc_core::sc_out<uint64_t> fifo_rdata{"fifo_rdata"};
  sc_core::sc_out<uint64_t> prefetch_cnt{"prefetch_cnt"};
  unsigned w = 0, r = 0, wa = 0, wb = 0, ra = 0, rb = 0, wc = 0, rc = 0;
  bool full = false, empty = true, af = false, ae = true, force = false,
       valid = false;
  uint64_t mem[4] = {}, data = 0;
  unsigned gray(unsigned b) { return b ^ (b >> 1); }
  unsigned binary(unsigned g) {
    unsigned b = 0;
    for (; g; g >>= 1)
      b ^= g;
    return b;
  }
  bool ps = false, pd = false;
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk_wr << clk_rd << rst_wr_n << rst_rd_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << clk_wr << clk_rd << rst_wr_n << rst_rd_n << fifo_wen
              << fifo_ren << cfg_fifo_afull_th << cfg_fifo_aempty_th
              << fifo_wdata;
  }
  void tick() {
    bool se = clk_wr.read() && !ps, de = clk_rd.read() && !pd;
    ps = clk_wr.read();
    pd = clk_rd.read();
    unsigned ow = w, orr = r, rseen = binary(rb), wseen = binary(wb);
    bool en = fifo_wen.read() && !full,
         deq = (!valid || fifo_ren.read()) && !empty;
    uint64_t rd = mem[r & 3];
    if (se && en)
      mem[w & 3] = fifo_wdata.read();
    if (!rst_wr_n.read()) {
      w = ra = rb = wc = 0;
      full = af = false;
    } else if (se) {
      unsigned diff = (w - rseen) & 7;
      unsigned wn = (w + en) & 7;
      bool big = (w & 3) >= (rseen & 3);
      bool addrfull = ((w >> 2) != (rseen >> 2)) ? big : !big;
      full = (en && wn == (rseen ^ 4)) || addrfull;
      af = (en && diff == cfg_fifo_afull_th.read()) ||
           diff > cfg_fifo_afull_th.read();
      wc = (diff + en) & 7;
      w = wn;
      rb = ra;
      ra = gray(orr);
    }
    if (!rst_rd_n.read()) {
      r = wa = wb = rc = 0;
      empty = ae = true;
      force = valid = false;
      data = 0;
    } else if (de) {
      if (deq)
        data = rd;
      if (fifo_ren.read() || (!valid && !empty))
        valid = !empty;
      unsigned diff = (wseen - r) & 7;
      unsigned rn = (r + deq) & 7;
      bool nf = rc > 4;
      empty = force || (deq && rn == wseen) || r == wseen;
      ae = (deq && diff == cfg_fifo_aempty_th.read()) ||
           diff < cfg_fifo_aempty_th.read();
      rc = (diff - deq) & 7;
      r = force ? wseen : rn;
      force = nf;
      wb = wa;
      wa = gray(ow);
    }
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() {
    fifo_full = full;
    fifo_afull = af;
    fifo_wcnt = wc;
    err_fifo_wilf = wc > 4;
    err_fifo_wof = fifo_wen.read() && full;
    fifo_empty = !valid;
    fifo_aempty = ae;
    fifo_rcnt = rc;
    err_fifo_rilf = rc > 4;
    err_fifo_ruf = fifo_ren.read() && !valid;
    fifo_rdata = data;
    prefetch_cnt = valid;
  }
};
} // namespace cbb_sc::tiny_afifo
