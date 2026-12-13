// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_arb_lru_params.h"
#include <systemc>
namespace cbb_sc::cbb_arb_lru {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<uint64_t> rst_n{"rst_n"};
  sc_core::sc_in<uint64_t> upd{"upd"};
  sc_core::sc_in<uint64_t> req{"req"};
  sc_core::sc_out<uint64_t> grt{"grt"};
  bool older[4][4] = {};
  unsigned choose() {
    unsigned g = 0;
    for (unsigned i = 0; i < 4; ++i) {
      bool blocked = false;
      for (unsigned j = 0; j < 4; ++j)
        if (i != j && ((req.read() >> j) & 1) &&
            (i < j ? older[i][j] : !older[j][i]))
          blocked = true;
      if (!blocked && ((req.read() >> i) & 1))
        g |= 1u << i;
    }
    return g;
  }
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk.pos() << rst_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << rst_n << upd << req;
  }
  void tick() {
    if (!(clk.event() && clk.read()) && rst_n.read())
      return;
    if (!rst_n.read()) {
      for (auto &row : older)
        for (auto &b : row)
          b = false;
    } else if (upd.read()) {
      unsigned g = choose();
      for (unsigned i = 0; i < 4; ++i)
        for (unsigned j = i + 1; j < 4; ++j)
          if (g & ((1u << i) | (1u << j)))
            older[i][j] = (g >> i) & 1;
    }
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() { grt = choose(); }
};
} // namespace cbb_sc::cbb_arb_lru
