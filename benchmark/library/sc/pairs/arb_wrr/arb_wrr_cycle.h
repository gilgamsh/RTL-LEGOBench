// SPDX-License-Identifier: MIT
#pragma once
#include "arb_wrr_params.h"
#include <systemc>
namespace cbb_sc::arb_wrr {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<uint64_t> rst_n{"rst_n"};
  sc_core::sc_in<uint64_t> req{"req"};
  sc_core::sc_in<uint64_t> sch_en{"sch_en"};
  sc_core::sc_in<uint64_t> cfg_weight{"cfg_weight"};
  sc_core::sc_out<uint64_t> req_exist{"req_exist"};
  sc_core::sc_out<uint64_t> gnt{"gnt"};
  sc_core::sc_out<uint64_t> gnt_hld{"gnt_hld"};
  unsigned cnt[4] = {}, mask = 0;
  bool pending = false;
  unsigned held() { return ((8 | (mask >> 1)) ^ mask) & 15; }
  unsigned eligible() {
    unsigned r = 0;
    for (unsigned j = 0; j < 4; ++j)
      if (cnt[j] > (pending && ((held() >> j) & 1)) && ((req.read() >> j) & 1))
        r |= 1u << j;
    return r;
  }
  unsigned choose() {
    unsigned r = eligible();
    if (r & mask)
      r &= mask;
    if (!r)
      for (unsigned j = 0; j < 4; ++j)
        if (((req.read() >> j) & 1) && ((cfg_weight.read() >> (2 * j)) & 3))
          r |= 1u << j;
    return r & (~r + 1);
  }
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk.pos() << rst_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << rst_n << req << sch_en << cfg_weight;
  }
  void tick() {
    if (!(clk.event() && clk.read()) && rst_n.read())
      return;
    if (!rst_n.read()) {
      for (auto &c : cnt)
        c = 0;
      mask = 0;
      pending = false;
    } else {
      unsigned g = choose(), h = held();
      bool reload = sch_en.read() && !eligible();
      for (unsigned j = 0; j < 4; ++j)
        if (reload)
          cnt[j] = (cfg_weight.read() >> (2 * j)) & 3;
        else if (pending && ((h >> j) & 1))
          cnt[j] = (cnt[j] - 1) & 3;
      if (sch_en.read()) {
        mask = 0;
        for (unsigned j = 0; j < 4; ++j)
          if (g && g < (1u << j))
            mask |= 1u << j;
      }
      pending = sch_en.read();
    }
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() {
    bool exists = false;
    for (unsigned j = 0; j < 4; ++j)
      if (((req.read() >> j) & 1) && ((cfg_weight.read() >> (2 * j)) & 3))
        exists = true;
    req_exist = exists;
    gnt = choose();
    gnt_hld = held();
  }
};
} // namespace cbb_sc::arb_wrr
