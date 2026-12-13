// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `column_selector`.
//
// RTL: benchmark/library/rtl/column_selector.sv
//
// Cycle-accurate companion for a combinational module: the RTL is an
// `always_comb` index into an unpacked array, so there are no registers to
// mirror. The method fires whenever an input changes, exactly like the RTL's
// implicit sensitivity list.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "column_selector_params.h"

namespace cbb_sc {
namespace column_selector {

template <typename P = Params>
class ColumnSelectorCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<std::uint64_t> i_data{"i_data"};
  sc_core::sc_in<std::uint64_t> i_col_sel{"i_col_sel"};
  sc_core::sc_out<std::uint64_t> o_data{"o_data"};

  SC_HAS_PROCESS(ColumnSelectorCycle);
  explicit ColumnSelectorCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << i_data << i_col_sel;
  }

 private:
  void eval() {
    const int index = static_cast<int>(i_col_sel.read() & mask_of(P::kSelectBits));
    const int shift = P::kWordBits * (P::kColumns - 1 - index);
    o_data.write((i_data.read() >> shift) & P::kWordMask);
  }
};

}  // namespace column_selector
}  // namespace cbb_sc
