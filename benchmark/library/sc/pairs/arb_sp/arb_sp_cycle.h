// SPDX-License-Identifier: MIT
#pragma once
#include "arb_sp_params.h"
#include <systemc>
namespace cbb_sc::arb_sp {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<uint64_t> req{"req"};
  sc_core::sc_out<uint64_t> req_exist{"req_exist"};
  sc_core::sc_out<uint64_t> gnt_pos{"gnt_pos"};
  sc_core::sc_out<uint64_t> gnt{"gnt"};
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(eval);
    sensitive << req;
  }
  void eval() {
    uint64_t seen = 0, pos = 0, g = 0;
    for (unsigned j = 0; j < 4; ++j) {
      if (j)
        pos |= seen << (j - 1);
      if (!seen && ((req.read() >> j) & 1))
        g = 1u << j;
      seen |= (req.read() >> j) & 1;
    }
    req_exist = seen;
    gnt_pos = pos;
    gnt = g;
  }
};
} // namespace cbb_sc::arb_sp
