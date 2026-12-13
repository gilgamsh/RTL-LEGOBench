// SPDX-License-Identifier: MIT
#pragma once
#include "tiny_sfifo_params.h"
#include <systemc>
namespace cbb_sc::tiny_sfifo {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<uint64_t> rst_n{"rst_n"};
  sc_core::sc_in<uint64_t> fifo_wen{"fifo_wen"};
  sc_core::sc_in<uint64_t> fifo_wdata{"fifo_wdata"};
  sc_core::sc_in<uint64_t> fifo_ren{"fifo_ren"};
  sc_core::sc_in<uint64_t> cfg_fifo_afull_th{"cfg_fifo_afull_th"};
  sc_core::sc_in<uint64_t> cfg_fifo_aempty_th{"cfg_fifo_aempty_th"};
  sc_core::sc_out<uint64_t> fifo_full{"fifo_full"};
  sc_core::sc_out<uint64_t> fifo_afull{"fifo_afull"};
  sc_core::sc_out<uint64_t> fifo_rdata{"fifo_rdata"};
  sc_core::sc_out<uint64_t> fifo_empty{"fifo_empty"};
  sc_core::sc_out<uint64_t> fifo_aempty{"fifo_aempty"};
  sc_core::sc_out<uint64_t> fifo_cnt{"fifo_cnt"};
  sc_core::sc_out<uint64_t> prefetch_cnt{"prefetch_cnt"};
  sc_core::sc_out<uint64_t> err_fifo_ilf{"err_fifo_ilf"};
  sc_core::sc_out<uint64_t> err_fifo_wof{"err_fifo_wof"};
  sc_core::sc_out<uint64_t> err_fifo_ruf{"err_fifo_ruf"};
  uint64_t mem[4] = {}, data = 0;
  unsigned w = 0, r = 0, n = 0;
  bool valid = false, af = false, ae = true;
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk.pos() << rst_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << rst_n << fifo_wen << fifo_wdata << fifo_ren
              << cfg_fifo_afull_th << cfg_fifo_aempty_th;
  }
  void tick() {
    if (!(clk.event() && clk.read()) && rst_n.read())
      return;
    bool pop = (!valid || fifo_ren.read()) && n > 0,
         push = fifo_wen.read() && n < 4;
    uint64_t rd = mem[r];
    if (push && clk.event() && clk.read())
      mem[w] = fifo_wdata.read();
    if (!rst_n.read()) {
      data = 0;
      w = r = n = 0;
      valid = false;
      af = false;
      ae = true;
    } else {
      if (pop) {
        data = rd;
        r = (r + 1) & 3;
      }
      if (fifo_ren.read() || (!valid && n > 0))
        valid = n > 0;
      if (push)
        w = (w + 1) & 3;
      n = n + push - pop;
      af = n > cfg_fifo_afull_th.read();
      ae = n < cfg_fifo_aempty_th.read();
    }
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() {
    fifo_full = n == 4;
    fifo_afull = af;
    fifo_rdata = data;
    fifo_empty = !valid;
    fifo_aempty = ae;
    fifo_cnt = n;
    prefetch_cnt = valid;
    err_fifo_ilf = 0;
    err_fifo_wof = fifo_wen.read() && n == 4;
    err_fifo_ruf = fifo_ren.read() && !valid;
  }
};
} // namespace cbb_sc::tiny_sfifo
