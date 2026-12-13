// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `inv_sbox`.
//
// RTL: benchmark/library/rtl/inv_sbox.sv
//
// Cycle-accurate companion for a combinational module: the RTL is a single
// `always_comb` case statement, so there are no registers to mirror and no
// clock to be sensitive to. The method fires whenever `i_data` changes, exactly
// like the RTL's sensitivity list.
#pragma once

#include <systemc>

#include <cstdint>

#include "aes_tables.h"
#include "../../common/cbb_sc_common.h"
#include "inv_sbox_params.h"

namespace cbb_sc {
namespace inv_sbox {

template <typename P = Params>
class InvSBoxCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<std::uint8_t> i_data{"i_data"};
  sc_core::sc_out<std::uint8_t> o_data{"o_data"};

  SC_HAS_PROCESS(InvSBoxCycle);
  explicit InvSBoxCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << i_data;
  }

 private:
  void eval() { o_data.write(aes::kInvSBox[i_data.read()]); }
};

}  // namespace inv_sbox
}  // namespace cbb_sc
