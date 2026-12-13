// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `prbs_gen_check`.
//
// RTL:      benchmark/library/rtl/prbs_gen_check.sv
// Contract: benchmark/library/contracts/prbs_0001.json
//
// Cycle-accurate companion with a SYNCHRONOUS ACTIVE-HIGH reset (no reset edge
// in the sensitivity list; the reset is applied inside the posedge eval).
//
//   Tn.pre  : rst/data_in sampled
//   Tn.edge : the WIDTH-bit combinational walk recomputes prbs_next and
//             mismatch_next from the PRE-edge state, then both registers load
//   Tn.post : data_out drives the mismatch register
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "prbs_gen_check_params.h"

namespace cbb_sc {
namespace prbs_gen_check {

template <typename P = ParamsT<0>>
class PrbsGenCheckCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<std::uint64_t> data_in{"data_in"};
  sc_core::sc_out<std::uint64_t> data_out{"data_out"};

  SC_HAS_PROCESS(PrbsGenCheckCycle);
  explicit PrbsGenCheckCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

 private:
  void compute_comb() {
    std::uint64_t work = prbs_reg_;
    mismatch_next_ = 0;
    for (int i = 0; i < P::kWidth; ++i) {
      const std::uint64_t feedback = ((work >> P::kFeedbackBit) ^ work) & 1u;
      const std::uint64_t in_bit = (data_in_ >> i) & 1u;
      mismatch_next_ |= (feedback ^ in_bit) << i;
      const std::uint64_t shifted = (P::kCheckMode == 0) ? feedback : in_bit;
      work = (work >> 1) | (shifted << (P::kPolyLength - 1));
    }
    prbs_next_ = work & P::kStateMask;
  }

  void update_regs() {
    if (rst.read()) {
      prbs_reg_ = P::kStateMask;
      data_out_reg_ = P::kWidthMask;
      return;
    }
    prbs_reg_ = prbs_next_;
    data_out_reg_ = mismatch_next_ & P::kWidthMask;
  }

  void drive_outputs() { data_out.write(data_out_reg_); }

  void eval() {
    data_in_ = data_in.read() & P::kWidthMask;
    compute_comb();
    update_regs();
    drive_outputs();
  }

  std::uint64_t data_in_ = 0;
  std::uint64_t prbs_reg_ = P::kStateMask;
  std::uint64_t prbs_next_ = P::kStateMask;
  std::uint64_t mismatch_next_ = 0;
  std::uint64_t data_out_reg_ = P::kWidthMask;
};

}  // namespace prbs_gen_check
}  // namespace cbb_sc
