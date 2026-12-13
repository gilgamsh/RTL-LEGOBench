// SPDX-License-Identifier: MIT
#pragma once
#include "bin2ohot_params.h"
#include <systemc>
namespace cbb_sc::bin2ohot {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<uint64_t> bin{"bin"};
  sc_core::sc_out<uint64_t> ohot{"ohot"};
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(eval);
    sensitive << bin;
  }
  void eval() {
    uint64_t v = 0;
    for (unsigned j = 0; j < 16; ++j)
      if (j == bin.read())
        v |= uint64_t(1) << j;
    ohot = v;
  }
};
} // namespace cbb_sc::bin2ohot
