// SPDX-License-Identifier: MIT
#pragma once
#include "bid_rw_reg_params.h"
#include <systemc>
namespace cbb_sc::bid_rw_reg {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<uint64_t> rst_cfg_n{"rst_cfg_n"};
  sc_core::sc_in<uint64_t> cs{"cs"};
  sc_core::sc_in<uint64_t> re{"re"};
  sc_core::sc_in<uint64_t> we{"we"};
  sc_core::sc_in<uint64_t> wd{"wd"};
  sc_core::sc_in<uint64_t> bwe{"bwe"};
  sc_core::sc_in<uint64_t> bwd{"bwd"};
  sc_core::sc_out<uint64_t> q{"q"};
  sc_core::sc_out<uint64_t> fwe{"fwe"};
  sc_core::sc_out<uint64_t> fre{"fre"};
  uint64_t reg = 90;
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk.pos() << rst_cfg_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << rst_cfg_n << cs << re << we << wd << bwe << bwd;
  }
  void tick() {
    if (!(clk.event() && clk.read()) && rst_cfg_n.read())
      return;
    bool fw = cs.read() && we.read();
    if (!rst_cfg_n.read())
      reg = 90;
    else if (fw || bwe.read())
      reg = fw ? wd.read() : bwd.read();
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() {
    q = reg;
    fwe = cs.read() && we.read();
    fre = cs.read() && re.read();
  }
};
} // namespace cbb_sc::bid_rw_reg
