// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `gcd_top_2`.
//
// RTL:      benchmark/library/rtl/gcd_top_2.sv (gcd_controlpath_4 + gcd_datapath_5)
// Contract: benchmark/library/contracts/gcd_0007.json
//
// Cycle-accurate companion. One `eval` per posedge, mirroring the RTL's
// register-transfer order, with plain member variables as the registers:
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only
//   Tn.post : outputs are driven from the post-edge registers
//
// The RTL reset is synchronous active-high, so the only sensitivity is
// clk.pos().
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "gcd_top_2_params.h"

namespace cbb_sc {
namespace gcd_top_2 {

template <typename P = Params>
class GcdTop2Cycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<std::uint64_t> a{"a"};
  sc_core::sc_in<std::uint64_t> b{"b"};
  sc_core::sc_in<bool> go{"go"};
  sc_core::sc_out<std::uint64_t> out{"out"};
  sc_core::sc_out<bool> done{"done"};

  SC_HAS_PROCESS(GcdTop2Cycle);
  explicit GcdTop2Cycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

 private:
  void reset() {
    curr_state_ = kS0;
    done_reg_ = false;
    a_ff_ = 0;
    b_ff_ = 0;
    out_ff_ = 0;
  }

  // Combinational wires, evaluated from the pre-edge inputs/registers (Tn.pre).
  void compute_comb() {
    // gcd_datapath_5.sv always_comb: operands come from the input ports while
    // the FSM is in S0, and from the registered operands otherwise.
    const std::uint64_t eq_a = (curr_state_ == kS0) ? (a.read() & P::kMask) : a_ff_;
    const std::uint64_t eq_b = (curr_state_ == kS0) ? (b.read() & P::kMask) : b_ff_;
    equal_ = (eq_a == eq_b) || (eq_a == 0) || (eq_b == 0);
    greater_than_ = eq_a > eq_b;

    // gcd_controlpath_4.sv next_state.
    next_state_ = curr_state_;
    switch (curr_state_) {
      case kS0:
        if (!go.read()) next_state_ = kS0;
        else if (equal_) next_state_ = kS1;
        else if (greater_than_) next_state_ = kS2;
        else next_state_ = kS3;
        break;
      case kS1: next_state_ = kS0; break;
      case kS2:
        if (equal_) next_state_ = kS1;
        else if (greater_than_) next_state_ = kS2;
        else next_state_ = kS3;
        break;
      case kS3:
        if (equal_) next_state_ = kS1;
        else if (greater_than_) next_state_ = kS2;
        else next_state_ = kS3;
        break;
      default: next_state_ = kS0; break;
    }

    // gcd_datapath_5.sv always_ff data inputs (pre-edge state/registers).
    next_a_ff_ = a_ff_;
    next_b_ff_ = b_ff_;
    next_out_ff_ = out_ff_;
    switch (curr_state_) {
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

  // Every register is written from pre-edge values (Tn.edge).
  void update_regs() {
    const std::uint8_t prev_state = curr_state_;
    curr_state_ = next_state_;
    a_ff_ = next_a_ff_;
    b_ff_ = next_b_ff_;
    out_ff_ = next_out_ff_;
    done_reg_ = (prev_state == kS1);
  }

  // Outputs are driven from the post-edge registers (Tn.post).
  void drive_outputs() {
    out.write(out_ff_);
    done.write(done_reg_);
  }

  void eval() {
    if (rst.read()) {
      reset();
      drive_outputs();
      return;
    }
    compute_comb();
    update_regs();
    drive_outputs();
  }

  std::uint8_t curr_state_ = kS0;
  bool done_reg_ = false;
  std::uint64_t a_ff_ = 0;
  std::uint64_t b_ff_ = 0;
  std::uint64_t out_ff_ = 0;

  std::uint8_t next_state_ = kS0;
  bool equal_ = false;
  bool greater_than_ = false;
  std::uint64_t next_a_ff_ = 0;
  std::uint64_t next_b_ff_ = 0;
  std::uint64_t next_out_ff_ = 0;
};

}  // namespace gcd_top_2
}  // namespace cbb_sc
