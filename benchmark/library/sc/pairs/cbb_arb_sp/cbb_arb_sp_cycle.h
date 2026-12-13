// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_arb_sp_params.h"
#include <systemc>
namespace cbb_sc::cbb_arb_sp {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<uint64_t> req{"req"};
  sc_core::sc_out<uint64_t> grt{"grt"};
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(eval);
    sensitive << req;
  }
  void eval() {
    uint64_t g = 0;
    for (int j = 3; j >= 0; --j)
      if ((req.read() >> j) & 1)
        g = 1u << j;
    grt = g;
  }
};
} // namespace cbb_sc::cbb_arb_sp
