// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_ohot2bin_params.h"
#include <systemc>
namespace cbb_sc::cbb_ohot2bin {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<uint64_t> ohot{"ohot"};
  sc_core::sc_out<uint64_t> bin{"bin"};
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(eval);
    sensitive << ohot;
  }
  void eval() {
    uint64_t v = 0;
    for (unsigned j = 0; j < 4; ++j)
      if ((ohot.read() >> j) & 1)
        v = j;
    bin = v;
  }
};
} // namespace cbb_sc::cbb_ohot2bin
