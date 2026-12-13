// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `poly_filter`.
//
// RTL: benchmark/library/rtl/poly_filter.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "poly_filter_params.h"

namespace cbb_sc {
namespace poly_filter {

template <typename P = Params>
class PolyFilterCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> arst_n{"arst_n"};
  sc_core::sc_in<std::uint64_t> valid_in{"valid_in"};
  sc_core::sc_in<std::uint64_t> phase{"phase"};
  sc_core::sc_in<std::uint64_t> sample_buffer_0{"sample_buffer_0"};
  sc_core::sc_in<std::uint64_t> sample_buffer_1{"sample_buffer_1"};
  sc_core::sc_in<std::uint64_t> sample_buffer_2{"sample_buffer_2"};
  sc_core::sc_in<std::uint64_t> sample_buffer_3{"sample_buffer_3"};
  sc_core::sc_in<std::uint64_t> sample_buffer_4{"sample_buffer_4"};
  sc_core::sc_in<std::uint64_t> sample_buffer_5{"sample_buffer_5"};
  sc_core::sc_in<std::uint64_t> sample_buffer_6{"sample_buffer_6"};
  sc_core::sc_in<std::uint64_t> sample_buffer_7{"sample_buffer_7"};
  sc_core::sc_out<std::uint64_t> filter_out{"filter_out"};
  sc_core::sc_out<std::uint64_t> valid{"valid"};

  SC_HAS_PROCESS(PolyFilterCycle);
  explicit PolyFilterCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << arst_n.neg();
  }

 private:
  void eval() {
    const std::uint64_t arst_n = this->arst_n.read() ? 1u : 0u;
    const std::uint64_t valid_in = this->valid_in.read();
    const std::uint64_t phase = this->phase.read();
    const std::uint64_t sample_buffer_0 = this->sample_buffer_0.read();
    const std::uint64_t sample_buffer_1 = this->sample_buffer_1.read();
    const std::uint64_t sample_buffer_2 = this->sample_buffer_2.read();
    const std::uint64_t sample_buffer_3 = this->sample_buffer_3.read();
    const std::uint64_t sample_buffer_4 = this->sample_buffer_4.read();
    const std::uint64_t sample_buffer_5 = this->sample_buffer_5.read();
    const std::uint64_t sample_buffer_6 = this->sample_buffer_6.read();
    const std::uint64_t sample_buffer_7 = this->sample_buffer_7.read();
    const std::uint64_t sample_reg_0 = sample_reg_0_;
    const std::uint64_t sample_reg_1 = sample_reg_1_;
    const std::uint64_t sample_reg_2 = sample_reg_2_;
    const std::uint64_t sample_reg_3 = sample_reg_3_;
    const std::uint64_t sample_reg_4 = sample_reg_4_;
    const std::uint64_t sample_reg_5 = sample_reg_5_;
    const std::uint64_t sample_reg_6 = sample_reg_6_;
    const std::uint64_t sample_reg_7 = sample_reg_7_;
    const std::uint64_t phase_reg = phase_reg_;
    const std::uint64_t valid_stage0 = valid_stage0_;
    const std::uint64_t valid_stage1 = valid_stage1_;
    const std::uint64_t coeff_0 = coeff_0_;
    const std::uint64_t coeff_1 = coeff_1_;
    const std::uint64_t coeff_2 = coeff_2_;
    const std::uint64_t coeff_3 = coeff_3_;
    const std::uint64_t coeff_4 = coeff_4_;
    const std::uint64_t coeff_5 = coeff_5_;
    const std::uint64_t coeff_6 = coeff_6_;
    const std::uint64_t coeff_7 = coeff_7_;
    const std::uint64_t sum_p0 = sum_p0_;
    const std::uint64_t sum_p1 = sum_p1_;
    const std::uint64_t sum_p2 = sum_p2_;
    const std::uint64_t sum_p3 = sum_p3_;
    const std::uint64_t valid_p0 = valid_p0_;
    const std::uint64_t valid_p1 = valid_p1_;
    const std::uint64_t valid_p2 = valid_p2_;
    const std::uint64_t valid_p3 = valid_p3_;
    const std::uint64_t filter_out = filter_out_;
    const std::uint64_t valid = valid_;
    std::uint64_t sample_reg_0_next = sample_reg_0;
    std::uint64_t sample_reg_1_next = sample_reg_1;
    std::uint64_t sample_reg_2_next = sample_reg_2;
    std::uint64_t sample_reg_3_next = sample_reg_3;
    std::uint64_t sample_reg_4_next = sample_reg_4;
    std::uint64_t sample_reg_5_next = sample_reg_5;
    std::uint64_t sample_reg_6_next = sample_reg_6;
    std::uint64_t sample_reg_7_next = sample_reg_7;
    std::uint64_t phase_reg_next = phase_reg;
    std::uint64_t valid_stage0_next = valid_stage0;
    std::uint64_t valid_stage1_next = valid_stage1;
    std::uint64_t coeff_0_next = coeff_0;
    std::uint64_t coeff_1_next = coeff_1;
    std::uint64_t coeff_2_next = coeff_2;
    std::uint64_t coeff_3_next = coeff_3;
    std::uint64_t coeff_4_next = coeff_4;
    std::uint64_t coeff_5_next = coeff_5;
    std::uint64_t coeff_6_next = coeff_6;
    std::uint64_t coeff_7_next = coeff_7;
    std::uint64_t sum_p0_next = sum_p0;
    std::uint64_t sum_p1_next = sum_p1;
    std::uint64_t sum_p2_next = sum_p2;
    std::uint64_t sum_p3_next = sum_p3;
    std::uint64_t valid_p0_next = valid_p0;
    std::uint64_t valid_p1_next = valid_p1;
    std::uint64_t valid_p2_next = valid_p2;
    std::uint64_t valid_p3_next = valid_p3;
    std::uint64_t filter_out_next = filter_out;
    std::uint64_t valid_next = valid;
    const std::uint64_t sb[8] = {sample_buffer_0, sample_buffer_1, sample_buffer_2, sample_buffer_3,
                                 sample_buffer_4, sample_buffer_5, sample_buffer_6, sample_buffer_7};
    const std::uint64_t sreg[8] = {sample_reg_0, sample_reg_1, sample_reg_2, sample_reg_3,
                                   sample_reg_4, sample_reg_5, sample_reg_6, sample_reg_7};
    const std::uint64_t coef[8] = {coeff_0, coeff_1, coeff_2, coeff_3,
                                   coeff_4, coeff_5, coeff_6, coeff_7};
    const std::uint64_t sum_p[4] = {sum_p0, sum_p1, sum_p2, sum_p3};
    const std::uint64_t valid_p[4] = {valid_p0, valid_p1, valid_p2, valid_p3};
    std::uint64_t coef_nx[8];
    std::uint64_t sreg_nx[8];
    std::uint64_t sum_nx[4];
    std::uint64_t vld_nx[4];

    if (arst_n == 0) {
      for (int i = 0; i < 8; ++i) { sreg_nx[i] = 0; }
      phase_reg_next = 0;
      valid_stage0_next = 0;
      valid_stage1_next = 0;
      for (int i = 0; i < 4; ++i) { sum_nx[i] = 0; vld_nx[i] = 0; }
      filter_out_next = 0;
      valid_next = 0;
    } else {
      // Stage 0: register the sample vector and the phase.
      if (valid_in != 0) {
        for (int i = 0; i < 8; ++i) sreg_nx[i] = sb[i] & mask_of(P::kDataWidth);
        phase_reg_next = phase & mask_of(P::kPhaseWidth);
        valid_stage0_next = 1;
      } else {
        for (int i = 0; i < 8; ++i) sreg_nx[i] = sreg[i];
        phase_reg_next = phase_reg;
        valid_stage0_next = 0;
      }
      valid_stage1_next = valid_stage0;
      // Stage 1: eight coeff_ram instances, each a registered read of the
      // constant default table (coefficient i equals i + 1).
      for (int j = 0; j < 8; ++j) {
        const std::uint64_t addr = ((phase_reg * P::kTaps) + static_cast<std::uint64_t>(j)) &
                                   mask_of(P::kAddrWidth);
        coef_nx[j] = addr + 1;
      }
      // Stage 2: products of the PRE-edge samples and coefficients.
      std::uint64_t sum_comb = 0;
      for (int k = 0; k < 8; ++k) {
        const std::uint64_t product =
            (sreg[k] * coef[k]) & mask_of(P::kDataWidth + P::kCoeffWidth);
        // adder_tree sign-extends each DATA_WIDTH+COEFF_WIDTH addend by GROWTH bits.
        const std::uint64_t ext = ((product >> (P::kDataWidth + P::kCoeffWidth - 1)) & 1u)
                                      ? (product | (mask_of(P::kGrowth) << (P::kDataWidth + P::kCoeffWidth)))
                                      : product;
        sum_comb = (sum_comb + ext) & mask_of(P::kAccWidth);
      }
      sum_nx[0] = sum_comb;
      vld_nx[0] = valid_stage1;
      for (int i = 1; i < 4; ++i) { sum_nx[i] = sum_p[i - 1]; vld_nx[i] = valid_p[i - 1]; }
      // Stage 4: output registration.
      filter_out_next = sum_p[3];
      valid_next = valid_p[3];
    }

    sample_reg_0_next = sreg_nx[0]; sample_reg_1_next = sreg_nx[1];
    sample_reg_2_next = sreg_nx[2]; sample_reg_3_next = sreg_nx[3];
    sample_reg_4_next = sreg_nx[4]; sample_reg_5_next = sreg_nx[5];
    sample_reg_6_next = sreg_nx[6]; sample_reg_7_next = sreg_nx[7];
    coeff_0_next = coef_nx[0]; coeff_1_next = coef_nx[1];
    coeff_2_next = coef_nx[2]; coeff_3_next = coef_nx[3];
    coeff_4_next = coef_nx[4]; coeff_5_next = coef_nx[5];
    coeff_6_next = coef_nx[6]; coeff_7_next = coef_nx[7];
    sum_p0_next = sum_nx[0]; sum_p1_next = sum_nx[1];
    sum_p2_next = sum_nx[2]; sum_p3_next = sum_nx[3];
    valid_p0_next = vld_nx[0]; valid_p1_next = vld_nx[1];
    valid_p2_next = vld_nx[2]; valid_p3_next = vld_nx[3];
    sample_reg_0_ = sample_reg_0_next;
    sample_reg_1_ = sample_reg_1_next;
    sample_reg_2_ = sample_reg_2_next;
    sample_reg_3_ = sample_reg_3_next;
    sample_reg_4_ = sample_reg_4_next;
    sample_reg_5_ = sample_reg_5_next;
    sample_reg_6_ = sample_reg_6_next;
    sample_reg_7_ = sample_reg_7_next;
    phase_reg_ = phase_reg_next;
    valid_stage0_ = valid_stage0_next;
    valid_stage1_ = valid_stage1_next;
    coeff_0_ = coeff_0_next;
    coeff_1_ = coeff_1_next;
    coeff_2_ = coeff_2_next;
    coeff_3_ = coeff_3_next;
    coeff_4_ = coeff_4_next;
    coeff_5_ = coeff_5_next;
    coeff_6_ = coeff_6_next;
    coeff_7_ = coeff_7_next;
    sum_p0_ = sum_p0_next;
    sum_p1_ = sum_p1_next;
    sum_p2_ = sum_p2_next;
    sum_p3_ = sum_p3_next;
    valid_p0_ = valid_p0_next;
    valid_p1_ = valid_p1_next;
    valid_p2_ = valid_p2_next;
    valid_p3_ = valid_p3_next;
    filter_out_ = filter_out_next;
    valid_ = valid_next;
    this->filter_out.write(filter_out_next);
    this->valid.write(valid_next);
  }

  std::uint64_t sample_reg_0_ = 0;
  std::uint64_t sample_reg_1_ = 0;
  std::uint64_t sample_reg_2_ = 0;
  std::uint64_t sample_reg_3_ = 0;
  std::uint64_t sample_reg_4_ = 0;
  std::uint64_t sample_reg_5_ = 0;
  std::uint64_t sample_reg_6_ = 0;
  std::uint64_t sample_reg_7_ = 0;
  std::uint64_t phase_reg_ = 0;
  std::uint64_t valid_stage0_ = 0;
  std::uint64_t valid_stage1_ = 0;
  std::uint64_t coeff_0_ = 0;
  std::uint64_t coeff_1_ = 0;
  std::uint64_t coeff_2_ = 0;
  std::uint64_t coeff_3_ = 0;
  std::uint64_t coeff_4_ = 0;
  std::uint64_t coeff_5_ = 0;
  std::uint64_t coeff_6_ = 0;
  std::uint64_t coeff_7_ = 0;
  std::uint64_t sum_p0_ = 0;
  std::uint64_t sum_p1_ = 0;
  std::uint64_t sum_p2_ = 0;
  std::uint64_t sum_p3_ = 0;
  std::uint64_t valid_p0_ = 0;
  std::uint64_t valid_p1_ = 0;
  std::uint64_t valid_p2_ = 0;
  std::uint64_t valid_p3_ = 0;
  std::uint64_t filter_out_ = 0;
  std::uint64_t valid_ = 0;
};

}  // namespace poly_filter
}  // namespace cbb_sc
