// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `encoder_control_64b66b`.
//
// RTL:      benchmark/library/rtl/encoder_control_64b66b.sv
// Contract: benchmark/library/contracts/64b66b_codec.json
//
// Cycle-accurate companion with a SYNCHRONOUS ACTIVE-HIGH reset, matching
// `always_ff @(posedge clk_in)`.
//
//   Tn.pre  : data/control sampled
//   Tn.edge : sync_ctrl_word, type_field and encoded_ctrl_words all load from
//             the pre-edge inputs (the table functions are pure)
//   Tn.post : the three output fields are driven
//
// The 66-bit line is carried as three fields because it does not fit in the
// 64-bit ports the pair convention uses.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "encoder_control_64b66b_params.h"

namespace cbb_sc {
namespace encoder_control_64b66b {

template <typename P = Params>
class EncoderControlCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<std::uint64_t> data_in{"data_in"};
  sc_core::sc_in<std::uint64_t> control_in{"control_in"};
  sc_core::sc_out<std::uint64_t> out_sync{"out_sync"};
  sc_core::sc_out<std::uint64_t> out_type{"out_type"};
  sc_core::sc_out<std::uint64_t> out_words{"out_words"};

  SC_HAS_PROCESS(EncoderControlCycle);
  explicit EncoderControlCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

 private:
  void eval() {
    if (rst.read()) {
      sync_word_ = 0;
      type_field_ = 0;
      ctrl_words_ = 0;
    } else {
      sync_word_ = P::kControlSync;
      type_field_ = type_field_for(data_in.read(), control_in.read()) & P::kTypeMask;
      ctrl_words_ = ctrl_words_for(data_in.read(), control_in.read()) & P::kWordsMask;
    }
    out_sync.write(sync_word_);
    out_type.write(type_field_);
    out_words.write(ctrl_words_);
  }

  std::uint64_t sync_word_ = 0;
  std::uint64_t type_field_ = 0;
  std::uint64_t ctrl_words_ = 0;
};

}  // namespace encoder_control_64b66b
}  // namespace cbb_sc
