// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `gcd_datapath_6`.
//
// RTL:      benchmark/library/rtl/gcd_datapath_6.sv
// Contract: benchmark/library/contracts/gcd_0007.json
//
// Cycle-accurate companion. One `eval` per posedge, mirroring the RTL's
// register-transfer order:
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only
//   Tn.post : outputs are driven from the post-edge registers
//
// `equal` is combinational (A_ff == B_ff) and is therefore recomputed from the
// post-edge registers; OUT is a register. The RTL reset is synchronous
// active-high.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "gcd_datapath_6_params.h"

namespace cbb_sc {
namespace gcd_datapath_6 {

template <typename P = Params>
class GcdDatapath6Cycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<std::uint64_t> a{"a"};
  sc_core::sc_in<std::uint64_t> b{"b"};
  sc_core::sc_in<std::uint8_t> controlpath_state{"controlpath_state"};
  sc_core::sc_out<bool> equal{"equal"};
  sc_core::sc_out<std::uint64_t> out{"out"};

  SC_HAS_PROCESS(GcdDatapath6Cycle);
  explicit GcdDatapath6Cycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

  void reset_regs() {
    a_ff_ = 0;
    b_ff_ = 0;
    k_ff_ = 0;
    out_ff_ = 0;
  }

  // always_comb: every next_* reads pre-edge registers only.
  void compute_comb() {
    const std::uint8_t state = controlpath_state.read() & 0x3u;
    next_a_ff_ = a_ff_;
    next_b_ff_ = b_ff_;
    next_k_ff_ = k_ff_;
    next_out_ff_ = out_ff_;
    const bool a_even = (a_ff_ & 1u) == 0;
    const bool b_even = (b_ff_ & 1u) == 0;
    switch (state) {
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

  void update_regs() {
    a_ff_ = next_a_ff_;
    b_ff_ = next_b_ff_;
    k_ff_ = next_k_ff_;
    out_ff_ = next_out_ff_;
  }

  void drive_outputs() {
    equal.write(a_ff_ == b_ff_);  // combinational, from post-edge registers
    out.write(out_ff_);
  }

  void eval() {
    compute_comb();
    if (rst.read()) {
      reset_regs();
    } else {
      update_regs();
    }
    drive_outputs();
  }

  std::uint64_t a_ff_ = 0;
  std::uint64_t b_ff_ = 0;
  std::uint64_t k_ff_ = 0;
  std::uint64_t out_ff_ = 0;

  std::uint64_t next_a_ff_ = 0;
  std::uint64_t next_b_ff_ = 0;
  std::uint64_t next_k_ff_ = 0;
  std::uint64_t next_out_ff_ = 0;
};

}  // namespace gcd_datapath_6
}  // namespace cbb_sc
