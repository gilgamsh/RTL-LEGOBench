// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `phase_rotation`.
//
// RTL:      benchmark/library/rtl/phase_rotation.sv
// Contract: benchmark/library/contracts/phase_rotation_0010.json
//
// Cycle-accurate companion.  The RTL has a single `always_ff @(posedge clk)`
// register stage and no reset at all, so this model has no rst_n port and is
// sensitive to clk.pos() only.  One `eval` per posedge mirrors the RTL's
// register-transfer order with plain member variables as the registers:
//
//   Tn.pre  : inputs sampled at the posedge
//   Tn.edge : the four input registers are written from pre-edge values
//   Tn.post : outputs are driven combinationally from the post-edge registers
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "phase_rotation_params.h"

namespace cbb_sc {
namespace phase_rotation {

template <typename P = Params>
class PhaseRotationCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<std::uint64_t> i_data_re{"i_data_re"};
  sc_core::sc_in<std::uint64_t> i_data_im{"i_data_im"};
  sc_core::sc_in<std::uint64_t> i_cos{"i_cos"};
  sc_core::sc_in<std::uint64_t> i_sin{"i_sin"};
  sc_core::sc_out<std::uint64_t> o_data_re{"o_data_re"};
  sc_core::sc_out<std::uint64_t> o_data_im{"o_data_im"};

  SC_HAS_PROCESS(PhaseRotationCycle);
  explicit PhaseRotationCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

  // Combinational wires.  The RTL's outputs are pure functions of the input
  // registers, so nothing is sampled from the pre-edge inputs here.
  void compute_comb() {}

  // Every register is written from pre-edge values (Tn.edge).
  void update_regs() {
    data_re_reg_ = i_data_re.read() & mask_of(P::kInDataWidth);
    data_im_reg_ = i_data_im.read() & mask_of(P::kInDataWidth);
    cos_reg_ = i_cos.read() & mask_of(P::kCosWidth);
    sin_reg_ = i_sin.read() & mask_of(P::kCosWidth);
  }

  // Outputs are driven from the post-edge registers (Tn.post).
  void drive_outputs() {
    const std::int64_t re = sign_extend(data_re_reg_, P::kInDataWidth);
    const std::int64_t im = sign_extend(data_im_reg_, P::kInDataWidth);
    const std::int64_t cs = sign_extend(cos_reg_, P::kCosWidth);
    const std::int64_t sn = sign_extend(sin_reg_, P::kCosWidth);

    const std::int64_t data_a = wrap_signed(cs * re, P::kMultWidth);
    const std::int64_t data_b = wrap_signed(sn * im, P::kMultWidth);
    const std::int64_t data_c = wrap_signed(sn * re, P::kMultWidth);
    const std::int64_t data_d = wrap_signed(cs * im, P::kMultWidth);

    o_data_re.write(static_cast<std::uint64_t>(wrap_signed(data_a - data_b, P::kSumWidth)) &
                    mask_of(P::kOutDataWidth));
    o_data_im.write(static_cast<std::uint64_t>(wrap_signed(data_c + data_d, P::kSumWidth)) &
                    mask_of(P::kOutDataWidth));
  }

  void eval() {
    compute_comb();
    update_regs();
    drive_outputs();
  }

  std::uint64_t data_re_reg_ = 0;
  std::uint64_t data_im_reg_ = 0;
  std::uint64_t cos_reg_ = 0;
  std::uint64_t sin_reg_ = 0;
};

}  // namespace phase_rotation
}  // namespace cbb_sc
