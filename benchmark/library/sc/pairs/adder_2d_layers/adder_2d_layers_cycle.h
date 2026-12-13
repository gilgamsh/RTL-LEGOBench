// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `adder_2d_layers`.
//
// RTL: benchmark/library/rtl/adder_2d_layers.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "adder_2d_layers_params.h"

namespace cbb_sc {
namespace adder_2d_layers {

template <typename P = Params>
class Adder2dLayersCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<std::uint64_t> i_enable{"i_enable"};
  sc_core::sc_in<std::uint64_t> i_data_i{"i_data_i"};
  sc_core::sc_in<std::uint64_t> i_data_q{"i_data_q"};
  sc_core::sc_out<std::uint64_t> o_data_i{"o_data_i"};
  sc_core::sc_out<std::uint64_t> o_data_q{"o_data_q"};
  sc_core::sc_out<std::uint64_t> o_energy{"o_energy"};

  SC_HAS_PROCESS(Adder2dLayersCycle);
  explicit Adder2dLayersCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

 private:
  void eval() {
    const std::uint64_t i_enable = this->i_enable.read();
    const std::uint64_t i_data_i = this->i_data_i.read();
    const std::uint64_t i_data_q = this->i_data_q.read();
    const std::uint64_t corr_i = corr_i_;
    const std::uint64_t corr_q = corr_q_;
    std::uint64_t corr_i_next = corr_i;
    std::uint64_t corr_q_next = corr_q;
    std::uint64_t o_data_i = 0;
    std::uint64_t o_data_q = 0;
    std::uint64_t o_energy = 0;
    auto tree = [&](std::uint64_t data) -> std::uint64_t {
      // REGS = 0, so every adder_tree_2d level is combinational and the tree
      // has no uninitialised state.
      std::int64_t v[8];
      for (int j = 0; j < 8; ++j) {
        v[j] = sign_extend((data >> (j * P::kNbwIn)) & mask_of(P::kNbwIn), P::kNbwIn);
      }
      std::int64_t l1[4];
      for (int j = 0; j < 4; ++j) {
        l1[j] = wrap_signed(v[2 * j] + v[2 * j + 1], P::kNbwIn + 1);
      }
      const std::int64_t l2_0 = wrap_signed(l1[0] + l1[1], P::kNbwIn + 2);
      const std::int64_t l2_1 = wrap_signed(l1[2] + l1[3], P::kNbwIn + 2);
      return static_cast<std::uint64_t>(wrap_signed(l2_0 + l2_1, P::kNbwIn + 3)) &
             mask_of(P::kNbwIn + P::kNLevels);
    };

    const std::uint64_t oi = tree(i_data_i);
    const std::uint64_t oq = tree(i_data_q);

    // Output register stage, enabled by i_enable.  The tree is combinational,
    // so its pre-edge and post-edge values are identical.
    corr_i_next = (i_enable != 0) ? oi : corr_i;
    corr_q_next = (i_enable != 0) ? oq : corr_q;

    // energy = correlation_i^2 + correlation_q^2, then a mid slice is exposed.
    const std::int64_t ci = sign_extend(corr_i_next, P::kNbwAdderTreeOut);
    const std::int64_t cq = sign_extend(corr_q_next, P::kNbwAdderTreeOut);
    const std::int64_t e_i = wrap_signed(ci * ci, 2 * P::kNbwAdderTreeOut);
    const std::int64_t e_q = wrap_signed(cq * cq, 2 * P::kNbwAdderTreeOut);
    const std::uint64_t energy =
        (static_cast<std::uint64_t>(e_i) + static_cast<std::uint64_t>(e_q)) &
        mask_of(2 * P::kNbwAdderTreeOut + 1);

    o_data_i = oi;
    o_data_q = oq;
    o_energy = (energy >> (2 * P::kNbwAdderTreeOut - P::kNbwEnergy + 1)) & mask_of(P::kNbwEnergy);
    corr_i_ = corr_i_next;
    corr_q_ = corr_q_next;
    this->o_data_i.write(o_data_i);
    this->o_data_q.write(o_data_q);
    this->o_energy.write(o_energy);
  }

  std::uint64_t corr_i_ = 0;
  std::uint64_t corr_q_ = 0;
};

}  // namespace adder_2d_layers
}  // namespace cbb_sc
