// SPDX-License-Identifier: MIT
#pragma once
#include "cbb_idpool_params.h"
#include <systemc>
namespace cbb_sc::cbb_idpool {
struct Cycle : sc_core::sc_module {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<uint64_t> rst_n{"rst_n"};
  sc_core::sc_in<uint64_t> alloc_id_en{"alloc_id_en"};
  sc_core::sc_in<uint64_t> rls_id_en{"rls_id_en"};
  sc_core::sc_in<uint64_t> rls_id{"rls_id"};
  sc_core::sc_out<uint64_t> id_avail{"id_avail"};
  sc_core::sc_out<uint64_t> alloc_id{"alloc_id"};
  unsigned bitmap = 0;
  unsigned first() {
    for (unsigned j = 0; j < 4; ++j)
      if (!(bitmap & (1u << j)))
        return j;
    return 0;
  }
  sc_core::sc_event updated;
  SC_HAS_PROCESS(Cycle);
  Cycle(sc_core::sc_module_name n) : sc_module(n) {
    SC_METHOD(tick);
    sensitive << clk.pos() << rst_n;
    dont_initialize();
    SC_METHOD(eval);
    sensitive << updated << rst_n << alloc_id_en << rls_id_en << rls_id;
  }
  void tick() {
    if (!(clk.event() && clk.read()) && rst_n.read())
      return;
    if (!rst_n.read())
      bitmap = 0;
    else {
      unsigned set = alloc_id_en.read() ? (1u << first()) : 0;
      unsigned clr = rls_id_en.read() ? (1u << rls_id.read()) : 0;
      bitmap = (bitmap & ~clr) | set;
    }
    updated.notify(sc_core::SC_ZERO_TIME);
  }
  void eval() {
    id_avail = bitmap != 15;
    alloc_id = first();
  }
};
} // namespace cbb_sc::cbb_idpool
