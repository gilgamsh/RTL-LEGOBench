// SPDX-License-Identifier: MIT
#pragma once
#include "sfifo_ctrl_params.h"
#include <systemc>
namespace cbb_sc::sfifo_ctrl {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<uint64_t> rst_n{"rst_n"};
  sc_core::sc_in<uint64_t> fifo_wen{"fifo_wen"};
  sc_core::sc_in<uint64_t> fifo_ren{"fifo_ren"};
  sc_core::sc_in<uint64_t> cfg_fifo_afull_th{"cfg_fifo_afull_th"};
  sc_core::sc_in<uint64_t> cfg_fifo_aempty_th{"cfg_fifo_aempty_th"};
  sc_core::sc_out<uint64_t> fifo_full{"fifo_full"};
  sc_core::sc_out<uint64_t> fifo_afull{"fifo_afull"};
  sc_core::sc_out<uint64_t> fifo_empty{"fifo_empty"};
  sc_core::sc_out<uint64_t> fifo_aempty{"fifo_aempty"};
  sc_core::sc_out<uint64_t> fifo_cnt{"fifo_cnt"};
  sc_core::sc_out<uint64_t> mem_wen{"mem_wen"};
  sc_core::sc_out<uint64_t> mem_waddr{"mem_waddr"};
  sc_core::sc_out<uint64_t> mem_ren{"mem_ren"};
  sc_core::sc_out<uint64_t> mem_raddr{"mem_raddr"};
  sc_core::sc_out<uint64_t> err_fifo_ilf{"err_fifo_ilf"};
  sc_core::sc_out<uint64_t> err_fifo_wof{"err_fifo_wof"};
  sc_core::sc_out<uint64_t> err_fifo_ruf{"err_fifo_ruf"};
  unsigned w = 0, r = 0, cnt = 0;
  bool full = false, empty = true, af = false, ae = true;
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk.pos() << rst_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << rst_n << fifo_wen << fifo_ren << cfg_fifo_afull_th
              << cfg_fifo_aempty_th;
  }
  void tick() {
    if (!(clk.event() && clk.read()) && rst_n.read())
      return;
    if (!rst_n.read()) {
      w = r = cnt = 0;
      full = af = false;
      empty = ae = true;
    } else {
      bool en = fifo_wen.read() && !full, de = fifo_ren.read() && !empty;
      unsigned total = full ? 4 : cnt;
      bool nf = (en && !de && cnt == 3)    ? true
                : ((de && full) || w != r) ? false
                                           : !empty;
      bool ne = (de && !en && cnt == 1)     ? true
                : ((en && empty) || w != r) ? false
                                            : empty;
      unsigned n = (total + en - de);
      af = n > cfg_fifo_afull_th.read();
      ae = n < cfg_fifo_aempty_th.read();
      cnt = (w - r + en - de) & 3;
      w = (w + en) & 3;
      r = (r + de) & 3;
      full = nf;
      empty = ne;
    }
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() {
    fifo_full = full;
    fifo_afull = af;
    fifo_empty = empty;
    fifo_aempty = ae;
    fifo_cnt = full ? 4 : cnt;
    mem_wen = fifo_wen.read() && !full;
    mem_ren = fifo_ren.read() && !empty;
    mem_waddr = w;
    mem_raddr = r;
    err_fifo_ilf =
        ((w == r) && !(full ^ empty)) || ((w != r) && (full || empty));
    err_fifo_wof = fifo_wen.read() && full;
    err_fifo_ruf = fifo_ren.read() && empty;
  }
};
} // namespace cbb_sc::sfifo_ctrl
