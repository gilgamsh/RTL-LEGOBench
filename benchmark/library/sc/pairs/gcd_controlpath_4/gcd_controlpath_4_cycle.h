// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `gcd_controlpath_4`.
//
// RTL:      benchmark/library/rtl/gcd_controlpath_4.sv
// Contract: benchmark/library/contracts/gcd_0007.json
//
// Cycle-accurate companion. One `eval` per posedge, mirroring the RTL's
// register-transfer order:
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only
//   Tn.post : outputs are driven from the post-edge registers
//
// `done` is a register (done <= (curr_state == S1)), so it is written from the
// pre-edge state. The RTL reset is synchronous active-high.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "gcd_controlpath_4_params.h"

namespace cbb_sc {
namespace gcd_controlpath_4 {

template <typename P = Params>
class GcdControlpath4Cycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<bool> go{"go"};
  sc_core::sc_in<bool> equal{"equal"};
  sc_core::sc_in<bool> greater_than{"greater_than"};
  sc_core::sc_out<std::uint8_t> controlpath_state{"controlpath_state"};
  sc_core::sc_out<bool> done{"done"};

  SC_HAS_PROCESS(GcdControlpath4Cycle);
  explicit GcdControlpath4Cycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

 private:
  void reset() {
    curr_state_ = kS0;
    done_reg_ = false;
  }

  void compute_comb() {
    switch (curr_state_) {
      case kS0:
        if (!go.read()) next_state_ = kS0;
        else if (equal.read()) next_state_ = kS1;
        else if (greater_than.read()) next_state_ = kS2;
        else next_state_ = kS3;
        break;
      case kS1: next_state_ = kS0; break;
      case kS2:
        if (equal.read()) next_state_ = kS1;
        else if (greater_than.read()) next_state_ = kS2;
        else next_state_ = kS3;
        break;
      case kS3:
        if (equal.read()) next_state_ = kS1;
        else if (greater_than.read()) next_state_ = kS2;
        else next_state_ = kS3;
        break;
      default: next_state_ = kS0; break;
    }
  }

  void update_regs() {
    const std::uint8_t prev_state = curr_state_;
    curr_state_ = next_state_;
    done_reg_ = (prev_state == kS1);
  }

  void drive_outputs() {
    controlpath_state.write(curr_state_);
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
  std::uint8_t next_state_ = kS0;
};

}  // namespace gcd_controlpath_4
}  // namespace cbb_sc
