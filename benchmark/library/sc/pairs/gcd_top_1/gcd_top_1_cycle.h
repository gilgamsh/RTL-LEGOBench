// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `gcd_top_1`.
//
// RTL:      benchmark/library/rtl/gcd_top_1.sv (gcd_controlpath_3 + gcd_datapath_6)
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
#include "gcd_top_1_params.h"

namespace cbb_sc {
namespace gcd_top_1 {

template <typename P = Params>
class GcdTop1Cycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<std::uint64_t> a{"a"};
  sc_core::sc_in<std::uint64_t> b{"b"};
  sc_core::sc_in<bool> go{"go"};
  sc_core::sc_out<std::uint64_t> out{"out"};
  sc_core::sc_out<bool> done{"done"};

  SC_HAS_PROCESS(GcdTop1Cycle);
  explicit GcdTop1Cycle(sc_core::sc_module_name name)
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
    k_ff_ = 0;
    out_ff_ = 0;
  }

  // Combinational wires, evaluated from the pre-edge inputs/registers (Tn.pre).
  void compute_comb() {
    // gcd_datapath_6.sv: equal is always (A_ff == B_ff), independent of state.
    equal_ = (a_ff_ == b_ff_);

    // gcd_controlpath_3.sv next_state.
    next_state_ = curr_state_;
    switch (curr_state_) {
      case kS0: next_state_ = go.read() ? kS2 : kS0; break;
      case kS1: next_state_ = kS0; break;
      case kS2: next_state_ = equal_ ? kS1 : kS2; break;
      default: next_state_ = kS0; break;
    }

    // gcd_datapath_6.sv next_* — all read pre-edge registers.
    next_a_ff_ = a_ff_;
    next_b_ff_ = b_ff_;
    next_k_ff_ = k_ff_;
    next_out_ff_ = out_ff_;
    const bool a_even = (a_ff_ & 1u) == 0;
    const bool b_even = (b_ff_ & 1u) == 0;
    switch (curr_state_) {
      case kS0:
        next_a_ff_ = a.read() & P::kMask;
        next_b_ff_ = b.read() & P::kMask;
        next_k_ff_ = 0;
        next_out_ff_ = 0;
        break;
      case kS1: {
        std::uint64_t gcd_val;
        if (a_ff_ == 0 && b_ff_ == 0) {
          gcd_val = 0;
        } else if (a_ff_ == 0) {
          gcd_val = (b_ff_ << k_ff_) & P::kMask;
        } else {
          gcd_val = (a_ff_ << k_ff_) & P::kMask;
        }
        next_out_ff_ = gcd_val;
        break;
      }
      case kS2:
        if (a_ff_ != 0 && b_ff_ != 0) {
          if (a_even && b_even) {
            next_a_ff_ = a_ff_ >> 1;
            next_b_ff_ = b_ff_ >> 1;
            next_k_ff_ = (k_ff_ + 1) & P::kKMask;
          } else if (a_even) {
            next_a_ff_ = a_ff_ >> 1;
          } else if (b_even) {
            next_b_ff_ = b_ff_ >> 1;
          } else if (a_ff_ >= b_ff_) {
            next_a_ff_ = (a_ff_ - b_ff_) >> 1;
            next_b_ff_ = b_ff_;
          } else {
            next_b_ff_ = (b_ff_ - a_ff_) >> 1;
            next_a_ff_ = a_ff_;
          }
        } else if (a_ff_ == 0 && b_ff_ != 0) {
          next_a_ff_ = b_ff_;
          next_b_ff_ = b_ff_;
        } else if (b_ff_ == 0 && a_ff_ != 0) {
          next_b_ff_ = a_ff_;
          next_a_ff_ = a_ff_;
        }
        break;
      default:
        next_a_ff_ = 0;
        next_b_ff_ = 0;
        next_k_ff_ = 0;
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
    k_ff_ = next_k_ff_;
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
  std::uint64_t k_ff_ = 0;
  std::uint64_t out_ff_ = 0;

  std::uint8_t next_state_ = kS0;
  bool equal_ = false;
  std::uint64_t next_a_ff_ = 0;
  std::uint64_t next_b_ff_ = 0;
  std::uint64_t next_k_ff_ = 0;
  std::uint64_t next_out_ff_ = 0;
};

}  // namespace gcd_top_1
}  // namespace cbb_sc
