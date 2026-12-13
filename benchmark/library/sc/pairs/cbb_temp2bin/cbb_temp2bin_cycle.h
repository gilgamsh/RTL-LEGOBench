// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_temp2bin_params.h"
#include <systemc>
namespace cbb_sc::cbb_temp2bin {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<uint64_t> temp{"temp"};
  sc_core::sc_out<uint64_t> bin{"bin"};
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(eval);
    sensitive << temp;
  }
  void eval() {
    uint64_t v = 0;
    for (unsigned j = 0; j < 7; ++j)
      if ((temp.read() >> j) & 1)
        v = j + 1;
    bin = v;
  }
};
} // namespace cbb_sc::cbb_temp2bin
