// SPDX-License-Identifier: MIT
#pragma once
#include "fifo_prefetch_params.h"
#include <systemc>
namespace cbb_sc::fifo_prefetch {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<uint64_t> rst_n{"rst_n"};
  sc_core::sc_in<uint64_t> raw_fifo_empty{"raw_fifo_empty"};
  sc_core::sc_in<uint64_t> zrl_fifo_ren{"zrl_fifo_ren"};
  sc_core::sc_in<uint64_t> mem_rdata{"mem_rdata"};
  sc_core::sc_out<uint64_t> raw_fifo_ren{"raw_fifo_ren"};
  sc_core::sc_out<uint64_t> zrl_fifo_empty{"zrl_fifo_empty"};
  sc_core::sc_out<uint64_t> zrl_fifo_rdata{"zrl_fifo_rdata"};
  sc_core::sc_out<uint64_t> zrl_fifo_ruf{"zrl_fifo_ruf"};
  sc_core::sc_out<uint64_t> mem_rdpl_ce{"mem_rdpl_ce"};
  sc_core::sc_out<uint64_t> prefetch_cnt{"prefetch_cnt"};
  unsigned empties = 3;
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk.pos() << rst_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << rst_n << raw_fifo_empty << zrl_fifo_ren
              << mem_rdata;
  }
  void tick() {
    if (!(clk.event() && clk.read()) && rst_n.read())
      return;
    bool ce = zrl_fifo_ren.read() ||
              ((empties & 2) && !((empties & 1) && raw_fifo_empty.read()));
    if (!rst_n.read())
      empties = 3;
    else if (ce)
      empties = ((empties << 1) | raw_fifo_empty.read()) & 3;
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() {
    bool e = (empties >> 1) & 1;
    bool ce =
        zrl_fifo_ren.read() || (e && !((empties & 1) && raw_fifo_empty.read()));
    raw_fifo_ren = (e || zrl_fifo_ren.read()) && !raw_fifo_empty.read();
    zrl_fifo_empty = e;
    zrl_fifo_rdata = mem_rdata.read();
    zrl_fifo_ruf = zrl_fifo_ren.read() && e;
    mem_rdpl_ce = ce ? 3 : 0;
    prefetch_cnt = 2 - (empties & 1) - ((empties >> 1) & 1);
  }
};
} // namespace cbb_sc::fifo_prefetch
