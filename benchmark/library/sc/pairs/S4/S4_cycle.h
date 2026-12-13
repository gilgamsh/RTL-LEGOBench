// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `S4`.
//
// RTL:      benchmark/library/rtl/S4.sv
// Contract: none in benchmark/library/contracts; the RTL table is the contract.
//
// Cycle-accurate companion. The RTL is purely combinational (a single
// always_comb case with no clock or reset), so the faithful cycle model is a
// combinational one: the output is recomputed whenever the input changes and
// is therefore bit-identical to the RTL at every instant. There is no clock
// port because the RTL has none.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "S4_params.h"

namespace cbb_sc {
namespace S4 {

template <typename P = Params>
class S4Cycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<std::uint64_t> i_data{"i_data"};
  sc_core::sc_out<std::uint64_t> o_data{"o_data"};

  SC_HAS_PROCESS(S4Cycle);
  explicit S4Cycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << i_data;
  }

 private:
  void eval() { o_data.write(P::lookup(i_data.read())); }
};

}  // namespace S4
}  // namespace cbb_sc
