// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_gray2bin_params.h"
#include <systemc>
namespace cbb_sc::cbb_gray2bin {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<uint64_t> gray{"gray"};
  sc_core::sc_out<uint64_t> bin{"bin"};
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(eval);
    sensitive << gray;
  }
  void eval() {
    uint64_t v = 0;
    unsigned b = 0;
    for (int j = 7; j >= 0; --j) {
      b ^= (gray.read() >> j) & 1;
      v |= uint64_t(b) << j;
    }
    bin = v;
  }
};
} // namespace cbb_sc::cbb_gray2bin
