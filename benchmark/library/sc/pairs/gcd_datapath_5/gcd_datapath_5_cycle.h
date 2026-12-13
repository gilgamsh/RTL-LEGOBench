// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `gcd_datapath_5`.
//
// RTL:      benchmark/library/rtl/gcd_datapath_5.sv
// Contract: benchmark/library/contracts/gcd_0007.json
//
// Cycle-accurate companion. One `eval` per posedge, mirroring the RTL's
// register-transfer order:
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only
//   Tn.post : outputs are driven from the post-edge registers
//
// `equal` and `greater_than` are combinational outputs and are therefore
// evaluated from the pre-edge state/operands even while rst is asserted; only
// A_ff/B_ff/OUT are reset. The RTL reset is synchronous active-high.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "gcd_datapath_5_params.h"

namespace cbb_sc {
namespace gcd_datapath_5 {

template <typename P = Params>
class GcdDatapath5Cycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<std::uint64_t> a{"a"};
  sc_core::sc_in<std::uint64_t> b{"b"};
  sc_core::sc_in<std::uint8_t> controlpath_state{"controlpath_state"};
  sc_core::sc_out<bool> equal{"equal"};
  sc_core::sc_out<bool> greater_than{"greater_than"};
  sc_core::sc_out<std::uint64_t> out{"out"};

  SC_HAS_PROCESS(GcdDatapath5Cycle);
  explicit GcdDatapath5Cycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

  void reset_regs() {
    a_ff_ = 0;
    b_ff_ = 0;
    out_ff_ = 0;
  }

  // always_comb: the comparison operands are the input ports while the FSM is
  // in S0 and the registered operands otherwise.
  void compute_comb() {
    const std::uint8_t state = controlpath_state.read() & 0x3u;
    const std::uint64_t x = (state == kS0) ? (a.read() & P::kMask) : a_ff_;
    const std::uint64_t y = (state == kS0) ? (b.read() & P::kMask) : b_ff_;
    equal_ = (x == y) || (x == 0) || (y == 0);
    greater_than_ = x > y;

    next_a_ff_ = a_ff_;
    next_b_ff_ = b_ff_;
    next_out_ff_ = out_ff_;
    switch (state) {
      case kS0:
        next_a_ff_ = a.read() & P::kMask;
        next_b_ff_ = b.read() & P::kMask;
        break;
      case kS1:
        next_out_ff_ = (a_ff_ == 0) ? b_ff_ : a_ff_;
        break;
      case kS2:
        if (greater_than_) next_a_ff_ = (a_ff_ - b_ff_) & P::kMask;
        break;
      case kS3:
        if (!equal_ && !greater_than_) next_b_ff_ = (b_ff_ - a_ff_) & P::kMask;
        break;
      default:
        next_a_ff_ = 0;
        next_b_ff_ = 0;
        next_out_ff_ = 0;
        break;
    }
  }

  void update_regs() {
    a_ff_ = next_a_ff_;
    b_ff_ = next_b_ff_;
    out_ff_ = next_out_ff_;
  }

  void drive_outputs() {
    // always_comb re-evaluates after the registers commit, and the
    // co-simulation samples one nanosecond after the posedge, so the
    // combinational outputs are recomputed from the POST-edge registers.
    const std::uint8_t state = controlpath_state.read() & 0x3u;
    const std::uint64_t x = (state == kS0) ? (a.read() & P::kMask) : a_ff_;
    const std::uint64_t y = (state == kS0) ? (b.read() & P::kMask) : b_ff_;
    equal.write((x == y) || (x == 0) || (y == 0));
    greater_than.write(x > y);
    out.write(out_ff_);
  }

  void eval() {
    compute_comb();  // always_comb always evaluates, reset or not
    if (rst.read()) {
      reset_regs();
    } else {
      update_regs();
    }
    drive_outputs();
  }

  std::uint64_t a_ff_ = 0;
  std::uint64_t b_ff_ = 0;
  std::uint64_t out_ff_ = 0;

  bool equal_ = false;
  bool greater_than_ = false;
  std::uint64_t next_a_ff_ = 0;
  std::uint64_t next_b_ff_ = 0;
  std::uint64_t next_out_ff_ = 0;
};

}  // namespace gcd_datapath_5
}  // namespace cbb_sc
