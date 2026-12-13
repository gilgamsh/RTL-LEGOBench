// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `cross_correlation`.
//
// RTL: benchmark/library/rtl/cross_correlation.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "cross_correlation_params.h"

namespace cbb_sc {
namespace cross_correlation {

template <typename P = Params>
class CrossCorrelationCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<std::uint64_t> i_enable{"i_enable"};
  sc_core::sc_in<std::uint64_t> i_data_i{"i_data_i"};
  sc_core::sc_in<std::uint64_t> i_data_q{"i_data_q"};
  sc_core::sc_in<std::uint64_t> i_conj_seq_i{"i_conj_seq_i"};
  sc_core::sc_in<std::uint64_t> i_conj_seq_q{"i_conj_seq_q"};
  sc_core::sc_out<std::uint64_t> o_energy{"o_energy"};

  SC_HAS_PROCESS(CrossCorrelationCycle);
  explicit CrossCorrelationCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

 private:
  void eval() {
    const std::uint64_t i_enable = this->i_enable.read();
    const std::uint64_t i_data_i = this->i_data_i.read();
    const std::uint64_t i_data_q = this->i_data_q.read();
    const std::uint64_t i_conj_seq_i = this->i_conj_seq_i.read();
    const std::uint64_t i_conj_seq_q = this->i_conj_seq_q.read();
    const std::uint64_t corr_i = corr_i_;
    const std::uint64_t corr_q = corr_q_;
    std::uint64_t corr_i_next = corr_i;
    std::uint64_t corr_q_next = corr_q;
    std::uint64_t o_energy = 0;
    // ---- correlate: rotate each I/Q pair by the conjugate-sequence bits and
    // truncate every term to NBW_ADDER_TREE_IN bits.
    std::uint64_t sum_i_1d = 0;
    std::uint64_t sum_q_1d = 0;
    for (int i = 0; i < P::kNsDataIn; ++i) {
      const int off = i * P::kNbwDataIn;
      const std::uint64_t ei = (i_data_i >> off) & mask_of(P::kNbwDataIn);
      const std::uint64_t eq = (i_data_q >> off) & mask_of(P::kNbwDataIn);
      const std::int64_t di = sign_extend(ei, P::kNbwDataIn);
      const std::int64_t dq = sign_extend(eq, P::kNbwDataIn);
      const std::int64_t add = wrap_signed(di + dq, P::kNbwDataIn + 1);
      const std::int64_t sub = wrap_signed(di - dq, P::kNbwDataIn + 1);
      const int si = static_cast<int>((i_conj_seq_i >> i) & 1u);
      const int sq = static_cast<int>((i_conj_seq_q >> i) & 1u);
      std::int64_t si_v = 0;
      std::int64_t sq_v = 0;
      switch ((si << 1) | sq) {
        case 0b00: si_v = sub;  sq_v = add;  break;
        case 0b01: si_v = add;  sq_v = -sub; break;
        case 0b10: si_v = -add; sq_v = sub;  break;
        default:   si_v = -sub; sq_v = -add; break;
      }
      sum_i_1d |= (static_cast<std::uint64_t>(wrap_signed(si_v, P::kNbwAdderTreeIn)) &
                   mask_of(P::kNbwAdderTreeIn)) << (i * P::kNbwAdderTreeIn);
      sum_q_1d |= (static_cast<std::uint64_t>(wrap_signed(sq_v, P::kNbwAdderTreeIn)) &
                   mask_of(P::kNbwAdderTreeIn)) << (i * P::kNbwAdderTreeIn);
    }

    // ---- adder_2d_layers: adder_tree_2d with REGS = 0, so every level is
    // combinational.  With NS_IN = 5 the last node of each level is a
    // pass-through (2*j+1 == func_nadd(i-1)).
    auto tree = [&](std::uint64_t data) -> std::uint64_t {
      std::int64_t v[5];
      for (int k = 0; k < 5; ++k) {
        v[k] = sign_extend((data >> (k * P::kNbwAdderTreeIn)) & mask_of(P::kNbwAdderTreeIn),
                           P::kNbwAdderTreeIn);
      }
      std::int64_t l1[3];
      l1[0] = wrap_signed(v[0] + v[1], P::kNbwAdderTreeIn + 1);
      l1[1] = wrap_signed(v[2] + v[3], P::kNbwAdderTreeIn + 1);
      l1[2] = wrap_signed(v[4], P::kNbwAdderTreeIn + 1);
      std::int64_t l2[2];
      l2[0] = wrap_signed(l1[0] + l1[1], P::kNbwAdderTreeIn + 2);
      l2[1] = wrap_signed(l1[2], P::kNbwAdderTreeIn + 2);
      return static_cast<std::uint64_t>(wrap_signed(l2[0] + l2[1], P::kNbwAdderTreeIn + 3)) &
             mask_of(P::kNbwAdderTreeIn + P::kNAdderLevels);
    };

    const std::uint64_t oi = tree(sum_i_1d);
    const std::uint64_t oq = tree(sum_q_1d);

    // ---- adder_2d_layers output register stage, enabled by i_enable.
    corr_i_next = (i_enable != 0) ? oi : corr_i;
    corr_q_next = (i_enable != 0) ? oq : corr_q;

    // ---- energy = correlation_i^2 + correlation_q^2, mid slice exposed.
    const std::int64_t ci = sign_extend(corr_i_next, P::kNbwAdderTreeOut);
    const std::int64_t cq = sign_extend(corr_q_next, P::kNbwAdderTreeOut);
    const std::int64_t e_i = wrap_signed(ci * ci, 2 * P::kNbwAdderTreeOut);
    const std::int64_t e_q = wrap_signed(cq * cq, 2 * P::kNbwAdderTreeOut);
    const std::uint64_t energy =
        (static_cast<std::uint64_t>(e_i) + static_cast<std::uint64_t>(e_q)) &
        mask_of(2 * P::kNbwAdderTreeOut + 1);

    o_energy = (energy >> (2 * P::kNbwAdderTreeOut - P::kNbwEnergy + 1)) & mask_of(P::kNbwEnergy);
    corr_i_ = corr_i_next;
    corr_q_ = corr_q_next;
    this->o_energy.write(o_energy);
  }

  std::uint64_t corr_i_ = 0;
  std::uint64_t corr_q_ = 0;
};

}  // namespace cross_correlation
}  // namespace cbb_sc
