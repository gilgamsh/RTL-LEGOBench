// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_busmux_params.h"
#include <systemc>
namespace cbb_sc::cbb_busmux {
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
    for (unsigned b = 0; b < 2; ++b)
      for (unsigned j = 0; j < 3; ++j)
        if (((sel.read() >> j) & 1) && ((bus.read() >> (2 * j + b)) & 1))
          v |= 1u << b;
    pld = v;
  }
};
} // namespace cbb_sc::cbb_busmux
