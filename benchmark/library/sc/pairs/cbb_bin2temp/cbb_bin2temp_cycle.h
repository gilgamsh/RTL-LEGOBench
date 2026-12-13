// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_bin2temp_params.h"
#include <systemc>
namespace cbb_sc::cbb_bin2temp {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<uint64_t> bin{"bin"};
  sc_core::sc_out<uint64_t> temp{"temp"};
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(eval);
    sensitive << bin;
  }
  void eval() {
    uint64_t v = 0;
    for (unsigned j = 0; j < 7; ++j)
      if (j < bin.read())
        v |= uint64_t(1) << j;
    temp = v;
  }
};
} // namespace cbb_sc::cbb_bin2temp
