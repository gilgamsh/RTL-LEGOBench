// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_cdc_dsync_params.h"
#include <systemc>
namespace cbb_sc::cbb_cdc_dsync {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<uint64_t> rst_n{"rst_n"};
  sc_core::sc_in<uint64_t> sync_in{"sync_in"};
  sc_core::sc_out<uint64_t> sync_out{"sync_out"};
  uint64_t a = 0, b = 0;
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk.pos() << rst_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << rst_n << sync_in;
  }
  void tick() {
    if (!(clk.event() && clk.read()) && rst_n.read())
      return;
    if (!rst_n.read()) {
      a = b = 0;
    } else {
      b = a;
      a = sync_in.read();
    }
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() { sync_out = b; }
};
} // namespace cbb_sc::cbb_cdc_dsync
