// SPDX-License-Identifier: MIT
#pragma once
#include "spi_rw_reg_params.h"
#include <systemc>
namespace cbb_sc::spi_rw_reg {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<uint64_t> rst_n{"rst_n"};
  sc_core::sc_in<uint64_t> sdi{"sdi"};
  sc_core::sc_in<uint64_t> spi_en{"spi_en"};
  sc_core::sc_in<uint64_t> spi_frm{"spi_frm"};
  sc_core::sc_in<uint64_t> spi_frm_fwe{"spi_frm_fwe"};
  sc_core::sc_out<uint64_t> csn{"csn"};
  sc_core::sc_out<uint64_t> sck{"sck"};
  sc_core::sc_out<uint64_t> sdo{"sdo"};
  sc_core::sc_out<uint64_t> sdoe{"sdoe"};
  sc_core::sc_out<uint64_t> spi_frm_bwd{"spi_frm_bwd"};
  sc_core::sc_out<uint64_t> spi_frm_bwe{"spi_frm_bwe"};
  sc_core::sc_out<uint64_t> spi_busy{"spi_busy"};
  bool start = false, active = false, busy = false, cap = false, oe = false,
       ck = true, bwe = false;
  unsigned div = 0, count = 0, frame = 0;
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk.pos() << rst_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << rst_n << sdi << spi_en << spi_frm << spi_frm_fwe;
  }
  void tick() {
    if (!(clk.event() && clk.read()) && rst_n.read())
      return;
    if (!rst_n.read()) {
      start = active = busy = cap = oe = bwe = false;
      ck = true;
      div = count = frame = 0;
    } else {
      bool half = active && div == 1, full = active && div >= 3;
      bool ns = spi_en.read() && spi_frm_fwe.read() && !busy;
      bool na = start ? true : (full && count == 0) ? false : active;
      bool nb = spi_frm_fwe.read() || start || active;
      unsigned nd = (start || div >= 3) ? 0 : active ? div + 1 : div;
      unsigned nc = start ? 7 : full ? (count - 1) & 7 : count;
      unsigned nf = start  ? spi_frm.read()
                    : full ? ((frame << 1) | cap) & 255
                           : frame;
      bool no = start                                                   ? true
                : (full && count == ((spi_frm.read() & 128) ? 4u : 0u)) ? false
                : (oe && !active)                                       ? false
                                                                        : oe;
      bwe = (spi_frm.read() & 128) && count == 0 && full;
      if (start || (full && count != 0))
        ck = false;
      else if (half)
        ck = true;
      if (half)
        cap = sdi.read();
      start = ns;
      active = na;
      busy = nb;
      div = nd;
      count = nc;
      frame = nf;
      oe = no;
    }
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() {
    csn = !active;
    sck = ck;
    sdo = (frame >> 7) & 1;
    sdoe = oe;
    spi_frm_bwd = (spi_frm.read() & 240) | (frame & 15);
    spi_frm_bwe = bwe;
    spi_busy = busy;
  }
};
} // namespace cbb_sc::spi_rw_reg
