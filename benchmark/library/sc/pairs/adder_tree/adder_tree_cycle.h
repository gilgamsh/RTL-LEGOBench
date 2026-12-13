// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `adder_tree`.
//
// RTL: benchmark/library/rtl/adder_tree.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "adder_tree_params.h"

namespace cbb_sc {
namespace adder_tree {

template <typename P = Params>
class AdderTreeCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> arst_n{"arst_n"};
  sc_core::sc_in<std::uint64_t> valid_in{"valid_in"};
  sc_core::sc_in<std::uint64_t> data_in_0{"data_in_0"};
  sc_core::sc_in<std::uint64_t> data_in_1{"data_in_1"};
  sc_core::sc_in<std::uint64_t> data_in_2{"data_in_2"};
  sc_core::sc_in<std::uint64_t> data_in_3{"data_in_3"};
  sc_core::sc_in<std::uint64_t> data_in_4{"data_in_4"};
  sc_core::sc_in<std::uint64_t> data_in_5{"data_in_5"};
  sc_core::sc_in<std::uint64_t> data_in_6{"data_in_6"};
  sc_core::sc_in<std::uint64_t> data_in_7{"data_in_7"};
  sc_core::sc_out<std::uint64_t> sum_out{"sum_out"};
  sc_core::sc_out<std::uint64_t> valid_out{"valid_out"};

  SC_HAS_PROCESS(AdderTreeCycle);
  explicit AdderTreeCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
    sensitive << clk.pos() << arst_n.neg();
  }

 private:
  void eval() {
    const std::uint64_t arst_n = this->arst_n.read() ? 1u : 0u;
    const std::uint64_t valid_in = this->valid_in.read();
    const std::uint64_t data_in_0 = this->data_in_0.read();
    const std::uint64_t data_in_1 = this->data_in_1.read();
    const std::uint64_t data_in_2 = this->data_in_2.read();
    const std::uint64_t data_in_3 = this->data_in_3.read();
    const std::uint64_t data_in_4 = this->data_in_4.read();
    const std::uint64_t data_in_5 = this->data_in_5.read();
    const std::uint64_t data_in_6 = this->data_in_6.read();
    const std::uint64_t data_in_7 = this->data_in_7.read();
    const std::uint64_t sum_p0 = sum_p0_;
    const std::uint64_t sum_p1 = sum_p1_;
    const std::uint64_t sum_p2 = sum_p2_;
    const std::uint64_t sum_p3 = sum_p3_;
    const std::uint64_t valid_p0 = valid_p0_;
    const std::uint64_t valid_p1 = valid_p1_;
    const std::uint64_t valid_p2 = valid_p2_;
    const std::uint64_t valid_p3 = valid_p3_;
    std::uint64_t sum_p0_next = sum_p0;
    std::uint64_t sum_p1_next = sum_p1;
    std::uint64_t sum_p2_next = sum_p2;
    std::uint64_t sum_p3_next = sum_p3;
    std::uint64_t valid_p0_next = valid_p0;
    std::uint64_t valid_p1_next = valid_p1;
    std::uint64_t valid_p2_next = valid_p2;
    std::uint64_t valid_p3_next = valid_p3;
    std::uint64_t sum_out = 0;
    std::uint64_t valid_out = 0;
    const std::uint64_t din[8] = {data_in_0, data_in_1, data_in_2, data_in_3,
                                  data_in_4, data_in_5, data_in_6, data_in_7};
    if (arst_n == 0) {
      sum_p0_next = 0; sum_p1_next = 0; sum_p2_next = 0; sum_p3_next = 0;
      valid_p0_next = 0; valid_p1_next = 0; valid_p2_next = 0; valid_p3_next = 0;
    } else {
      // sum_comb accumulates in OUTPUT_WIDTH bits; each addend is the
      // GROWTH-bit sign extension of data_in[i][DATA_WIDTH-1].
      std::uint64_t sum_comb = 0;
      for (int i = 0; i < P::kNumInputs; ++i) {
        const std::uint64_t raw = din[i] & mask_of(P::kDataWidth);
        const std::uint64_t ext = ((raw >> (P::kDataWidth - 1)) & 1u)
                                      ? (raw | (mask_of(P::kGrowth) << P::kDataWidth))
                                      : raw;
        sum_comb = (sum_comb + ext) & mask_of(P::kOutputWidth);
      }
      sum_p0_next = sum_comb;
      valid_p0_next = (valid_in != 0) ? 1u : 0u;
      sum_p1_next = sum_p0; valid_p1_next = valid_p0;
      sum_p2_next = sum_p1; valid_p2_next = valid_p1;
      sum_p3_next = sum_p2; valid_p3_next = valid_p2;
    }
    // Outputs are the POST-edge registers, as in the RTL's continuous assign.
    sum_out = sum_p3_next;
    valid_out = valid_p3_next;
    sum_p0_ = sum_p0_next;
    sum_p1_ = sum_p1_next;
    sum_p2_ = sum_p2_next;
    sum_p3_ = sum_p3_next;
    valid_p0_ = valid_p0_next;
    valid_p1_ = valid_p1_next;
    valid_p2_ = valid_p2_next;
    valid_p3_ = valid_p3_next;
    this->sum_out.write(sum_out);
    this->valid_out.write(valid_out);
  }

  std::uint64_t sum_p0_ = 0;
  std::uint64_t sum_p1_ = 0;
  std::uint64_t sum_p2_ = 0;
  std::uint64_t sum_p3_ = 0;
  std::uint64_t valid_p0_ = 0;
  std::uint64_t valid_p1_ = 0;
  std::uint64_t valid_p2_ = 0;
  std::uint64_t valid_p3_ = 0;
};

}  // namespace adder_tree
}  // namespace cbb_sc
