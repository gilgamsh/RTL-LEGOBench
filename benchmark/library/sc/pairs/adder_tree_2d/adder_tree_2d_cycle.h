// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `adder_tree_2d`.
//
// RTL: benchmark/library/rtl/adder_tree_2d.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "adder_tree_2d_params.h"

namespace cbb_sc {
namespace adder_tree_2d {

template <typename P = Params>
class AdderTree2dCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<std::uint64_t> i_data{"i_data"};
  sc_core::sc_out<std::uint64_t> o_data{"o_data"};

  SC_HAS_PROCESS(AdderTree2dCycle);
  explicit AdderTree2dCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

 private:
  void eval() {
    const std::uint64_t i_data = this->i_data.read();
    const std::uint64_t n0_0 = n0_0_;
    const std::uint64_t n0_1 = n0_1_;
    const std::uint64_t n0_2 = n0_2_;
    const std::uint64_t n0_3 = n0_3_;
    const std::uint64_t n0_4 = n0_4_;
    const std::uint64_t n0_5 = n0_5_;
    const std::uint64_t n0_6 = n0_6_;
    const std::uint64_t n0_7 = n0_7_;
    const std::uint64_t n2_0 = n2_0_;
    const std::uint64_t n2_1 = n2_1_;
    std::uint64_t n0_0_next = n0_0;
    std::uint64_t n0_1_next = n0_1;
    std::uint64_t n0_2_next = n0_2;
    std::uint64_t n0_3_next = n0_3;
    std::uint64_t n0_4_next = n0_4;
    std::uint64_t n0_5_next = n0_5;
    std::uint64_t n0_6_next = n0_6;
    std::uint64_t n0_7_next = n0_7;
    std::uint64_t n2_0_next = n2_0;
    std::uint64_t n2_1_next = n2_1;
    std::uint64_t o_data = 0;
    const std::int64_t l0[8] = {sign_extend(n0_0, P::kNbwIn), sign_extend(n0_1, P::kNbwIn),
                                sign_extend(n0_2, P::kNbwIn), sign_extend(n0_3, P::kNbwIn),
                                sign_extend(n0_4, P::kNbwIn), sign_extend(n0_5, P::kNbwIn),
                                sign_extend(n0_6, P::kNbwIn), sign_extend(n0_7, P::kNbwIn)};
    const std::int64_t l2[2] = {sign_extend(n2_0, P::kNbwIn + 2), sign_extend(n2_1, P::kNbwIn + 2)};

    // Level 0 inputs, unpacked from the packed i_data vector.
    std::int64_t in0[8];
    for (int j = 0; j < 8; ++j) {
      in0[j] = sign_extend((i_data >> (j * P::kNbwIn)) & mask_of(P::kNbwIn), P::kNbwIn);
    }
    // Level 0 is registered (REGS[0] = 1).
    n0_0_next = static_cast<std::uint64_t>(in0[0]) & mask_of(P::kNbwIn);
    n0_1_next = static_cast<std::uint64_t>(in0[1]) & mask_of(P::kNbwIn);
    n0_2_next = static_cast<std::uint64_t>(in0[2]) & mask_of(P::kNbwIn);
    n0_3_next = static_cast<std::uint64_t>(in0[3]) & mask_of(P::kNbwIn);
    n0_4_next = static_cast<std::uint64_t>(in0[4]) & mask_of(P::kNbwIn);
    n0_5_next = static_cast<std::uint64_t>(in0[5]) & mask_of(P::kNbwIn);
    n0_6_next = static_cast<std::uint64_t>(in0[6]) & mask_of(P::kNbwIn);
    n0_7_next = static_cast<std::uint64_t>(in0[7]) & mask_of(P::kNbwIn);

    // Level 1 is combinational (REGS[1] = 0) and reads the pre-edge level-0
    // registers.  With NS_IN = 8 every node is a two-input sum.
    std::int64_t l1[4];
    for (int j = 0; j < 4; ++j) {
      l1[j] = wrap_signed(l0[2 * j] + l0[2 * j + 1], P::kNbwIn + 1);
    }
    // Level 2 is registered (REGS[2] = 1).
    const std::int64_t l2_0_nx = wrap_signed(l1[0] + l1[1], P::kNbwIn + 2);
    const std::int64_t l2_1_nx = wrap_signed(l1[2] + l1[3], P::kNbwIn + 2);
    n2_0_next = static_cast<std::uint64_t>(l2_0_nx) & mask_of(P::kNbwIn + 2);
    n2_1_next = static_cast<std::uint64_t>(l2_1_nx) & mask_of(P::kNbwIn + 2);
    (void)l2;

    // Level 3 is combinational and reads the POST-edge level-2 registers, so
    // o_data is a continuous assign of the final adder.
    o_data = static_cast<std::uint64_t>(wrap_signed(l2_0_nx + l2_1_nx, P::kNbwIn + 3)) &
             mask_of(P::kNbwIn + P::kNLevels);
    n0_0_ = n0_0_next;
    n0_1_ = n0_1_next;
    n0_2_ = n0_2_next;
    n0_3_ = n0_3_next;
    n0_4_ = n0_4_next;
    n0_5_ = n0_5_next;
    n0_6_ = n0_6_next;
    n0_7_ = n0_7_next;
    n2_0_ = n2_0_next;
    n2_1_ = n2_1_next;
    this->o_data.write(o_data);
  }

  std::uint64_t n0_0_ = 0;
  std::uint64_t n0_1_ = 0;
  std::uint64_t n0_2_ = 0;
  std::uint64_t n0_3_ = 0;
  std::uint64_t n0_4_ = 0;
  std::uint64_t n0_5_ = 0;
  std::uint64_t n0_6_ = 0;
  std::uint64_t n0_7_ = 0;
  std::uint64_t n2_0_ = 0;
  std::uint64_t n2_1_ = 0;
};

}  // namespace adder_tree_2d
}  // namespace cbb_sc
