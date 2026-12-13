// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `helmholtz_resonator`.
//
// RTL:      benchmark/library/rtl/helmholtz_resonator.sv
// Contract: benchmark/library/contracts/helmholtz_0001.json
//
// Cycle-accurate companion.  The RTL has two `always_ff @(posedge clk)` blocks
// with a *synchronous* active-high reset, so M_P is sensitive to clk.pos() only
// and `rst` is an ordinary input port.  Three explicit phases per edge mirror
// the RTL: combinational frequency/next-state/coefficient logic, then the
// register update from pre-edge values, then the output drive.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "helmholtz_resonator_params.h"

namespace cbb_sc {
namespace helmholtz_resonator {

template <typename P = Params>
class HelmholtzResonatorCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<std::uint64_t> rst{"rst"};
  sc_core::sc_in<std::uint64_t> calibrate{"calibrate"};
  sc_core::sc_in<std::uint64_t> audio_in{"audio_in"};
  sc_core::sc_in<std::uint64_t> target_freq{"target_freq"};
  sc_core::sc_in<std::uint64_t> q_factor{"q_factor"};
  sc_core::sc_out<std::uint64_t> cal_done{"cal_done"};
  sc_core::sc_out<std::uint64_t> audio_out{"audio_out"};

  SC_HAS_PROCESS(HelmholtzResonatorCycle);
  explicit HelmholtzResonatorCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

  // Combinational wires, evaluated from the pre-edge inputs (Tn.pre).
  void compute_comb() {
    const std::uint64_t target = target_freq.read() & mask_of(16);
    freq_error_ = (target > current_freq_) ? (target - current_freq_)
                                           : (current_freq_ - target);
    error_percent_ = 0;
    if (target != 0) {
      error_percent_ = static_cast<std::uint64_t>(((freq_error_ * 100u) & 0xFFFFFFFFu) / target);
    }

    next_state_ = state_;
    switch (state_) {
      case 0:
        if (calibrate.read() != 0) next_state_ = 1;
        break;
      case 1:
        if ((target == 0) ||
            (error_percent_ < static_cast<std::uint64_t>(P::kCalTolerance)))
          next_state_ = 2;
        break;
      case 2:
        if (calibrate.read() == 0) next_state_ = 3;
        break;
      case 3:
        if (calibrate.read() != 0) next_state_ = 1;
        break;
      default:
        break;
    }

    coeff_a_ = sign_extend(calibration_factor_ & mask_of(16), 16);
    coeff_b_ = sign_extend(q_factor.read() & mask_of(8), 16);
  }

  // Every register is written from pre-edge values (Tn.edge).
  void update_regs() {
    const std::uint64_t target = target_freq.read() & mask_of(16);
    const int prev_state = state_;
    const std::uint64_t prev_calibration_factor = calibration_factor_;

    if (rst.read() != 0) {
      state_ = 0;
      calibration_factor_ = 128;
      current_freq_ = 100;
      cal_done_ = false;
      x_ = 0;
      y_ = 0;
      fb_ = 0;
      return;
    }

    state_ = next_state_;
    if (prev_state == 1) {
      if (current_freq_ < target) {
        calibration_factor_ = (calibration_factor_ + 1) & mask_of(16);
      } else if (current_freq_ > target) {
        calibration_factor_ = (calibration_factor_ - 1) & mask_of(16);
      }
      // Pre-edge calibration_factor: the RTL uses a nonblocking assignment.
      current_freq_ = (prev_calibration_factor * 2) & mask_of(16);
    }
    cal_done_ = (prev_state == 2);

    if (prev_state == 3) {
      const std::int64_t audio = sign_extend(audio_in.read(), P::kWidth);
      // Verilog `*` is self-determined at max(L,R) = WIDTH bits, so the
      // product is truncated to WIDTH *before* the arithmetic shift.
      const std::int64_t shifted_b = wrap_signed(fb_ * coeff_b_, P::kWidth) >> P::kFracBits;
      const std::int64_t next_x = wrap_signed(audio - wrap_signed(shifted_b, P::kWidth), P::kWidth);
      const std::int64_t shifted_a = wrap_signed(x_ * coeff_a_, P::kWidth) >> P::kFracBits;
      const std::int64_t next_y = wrap_signed(shifted_a, P::kWidth);
      fb_ = y_;
      x_ = next_x;
      y_ = next_y;
    } else {
      x_ = 0;
      y_ = 0;
      fb_ = 0;
    }
  }

  // Outputs are driven from the post-edge registers (Tn.post).
  void drive_outputs() {
    cal_done.write(cal_done_ ? 1u : 0u);
    audio_out.write(static_cast<std::uint64_t>(y_) & mask_of(P::kWidth));
  }

  void eval() {
    compute_comb();
    update_regs();
    drive_outputs();
  }

  int state_ = 0;
  std::uint64_t calibration_factor_ = 128;
  std::uint64_t current_freq_ = 100;
  bool cal_done_ = false;
  std::int64_t x_ = 0;
  std::int64_t y_ = 0;
  std::int64_t fb_ = 0;

  std::uint64_t freq_error_ = 0;
  std::uint64_t error_percent_ = 0;
  int next_state_ = 0;
  std::int64_t coeff_a_ = 0;
  std::int64_t coeff_b_ = 0;
};

}  // namespace helmholtz_resonator
}  // namespace cbb_sc
