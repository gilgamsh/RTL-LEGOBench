// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_binmux_params.h"
#include <systemc>
namespace cbb_sc::cbb_binmux {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<uint64_t> sel{"sel"};
  sc_core::sc_in<uint64_t> bus{"bus"};
  sc_core::sc_out<uint64_t> pld{"pld"};
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(eval);
    sensitive << sel << bus;
  }
  void eval() {
    uint64_t v = 0;
    for (unsigned j = 0; j < 3; ++j)
      if (j == (sel.read() & 3))
        v |= (bus.read() >> (2 * j)) & 3;
    pld = v;
  }
};
} // namespace cbb_sc::cbb_binmux
