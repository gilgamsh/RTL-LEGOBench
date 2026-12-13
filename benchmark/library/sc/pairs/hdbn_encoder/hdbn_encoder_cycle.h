// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `hdbn_encoder`.
//
// RTL: benchmark/library/rtl/hdbn_encoder.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "hdbn_encoder_params.h"

namespace cbb_sc {
namespace hdbn_encoder {

template <typename P = Params>
class HdbnEncoderCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk_in{"clk_in"};
  sc_core::sc_in<bool> reset_in{"reset_in"};
  sc_core::sc_in<std::uint64_t> clk_enable_in{"clk_enable_in"};
  sc_core::sc_in<std::uint64_t> data_in{"data_in"};
  sc_core::sc_in<std::uint64_t> output_gate_in{"output_gate_in"};
  sc_core::sc_out<std::uint64_t> p_out{"p_out"};
  sc_core::sc_out<std::uint64_t> n_out{"n_out"};

  SC_HAS_PROCESS(HdbnEncoderCycle);
  explicit HdbnEncoderCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk_in.pos() << reset_in.pos();
  }

 private:
  void eval() {
    const std::uint64_t reset_in = this->reset_in.read() ? 1u : 0u;
    const std::uint64_t clk_enable_in = this->clk_enable_in.read();
    const std::uint64_t data_in = this->data_in.read();
    const std::uint64_t output_gate_in = this->output_gate_in.read();
    const std::uint64_t zero_count = zero_count_;
    const std::uint64_t last_polarity = last_polarity_;
    const std::uint64_t pulse_parity = pulse_parity_;
    const std::uint64_t p_pipe_0 = p_pipe_0_;
    const std::uint64_t p_pipe_1 = p_pipe_1_;
    const std::uint64_t p_pipe_2 = p_pipe_2_;
    const std::uint64_t p_pipe_3 = p_pipe_3_;
    const std::uint64_t p_pipe_4 = p_pipe_4_;
    const std::uint64_t p_pipe_5 = p_pipe_5_;
    const std::uint64_t n_pipe_0 = n_pipe_0_;
    const std::uint64_t n_pipe_1 = n_pipe_1_;
    const std::uint64_t n_pipe_2 = n_pipe_2_;
    const std::uint64_t n_pipe_3 = n_pipe_3_;
    const std::uint64_t n_pipe_4 = n_pipe_4_;
    const std::uint64_t n_pipe_5 = n_pipe_5_;
    std::uint64_t zero_count_next = zero_count;
    std::uint64_t last_polarity_next = last_polarity;
    std::uint64_t pulse_parity_next = pulse_parity;
    std::uint64_t p_pipe_0_next = p_pipe_0;
    std::uint64_t p_pipe_1_next = p_pipe_1;
    std::uint64_t p_pipe_2_next = p_pipe_2;
    std::uint64_t p_pipe_3_next = p_pipe_3;
    std::uint64_t p_pipe_4_next = p_pipe_4;
    std::uint64_t p_pipe_5_next = p_pipe_5;
    std::uint64_t n_pipe_0_next = n_pipe_0;
    std::uint64_t n_pipe_1_next = n_pipe_1;
    std::uint64_t n_pipe_2_next = n_pipe_2;
    std::uint64_t n_pipe_3_next = n_pipe_3;
    std::uint64_t n_pipe_4_next = n_pipe_4;
    std::uint64_t n_pipe_5_next = n_pipe_5;
    std::uint64_t p_out = 0;
    std::uint64_t n_out = 0;
    const std::uint64_t p_cur[6] = {p_pipe_0, p_pipe_1, p_pipe_2, p_pipe_3, p_pipe_4, p_pipe_5};
    const std::uint64_t n_cur[6] = {n_pipe_0, n_pipe_1, n_pipe_2, n_pipe_3, n_pipe_4, n_pipe_5};
    std::uint64_t p_nx[6];
    std::uint64_t n_nx[6];
    for (int i = 0; i < 6; ++i) { p_nx[i] = p_cur[i]; n_nx[i] = n_cur[i]; }
    const std::uint64_t zc = zero_count & mask_of(P::kZeroCountWidth);

    if (reset_in != 0) {
      zero_count_next = 0;
      last_polarity_next = 0;
      pulse_parity_next = 0;
      for (int i = 0; i < 6; ++i) { p_nx[i] = 0; n_nx[i] = 0; }
    } else if (clk_enable_in != 0) {
      for (int i = 5; i > 0; --i) { p_nx[i] = p_cur[i - 1]; n_nx[i] = n_cur[i - 1]; }
      p_nx[0] = 0;
      n_nx[0] = 0;
      if (data_in != 0) {
        // AMI mark: alternate polarity (positive is logic 1).
        p_nx[0] = (~last_polarity) & 1u;
        n_nx[0] = last_polarity & 1u;
        last_polarity_next = (~last_polarity) & 1u;
        pulse_parity_next = (~pulse_parity) & 1u;
        zero_count_next = 0;
      } else if (zc == static_cast<std::uint64_t>(P::kEncoderType)) {
        if ((P::kEncoderType == 3) && (pulse_parity != 0)) {
          p_nx[0] = last_polarity & 1u;
          n_nx[0] = (~last_polarity) & 1u;
        } else {
          p_nx[P::kEncoderType] = (~last_polarity) & 1u;
          n_nx[P::kEncoderType] = last_polarity & 1u;
          p_nx[0] = (~last_polarity) & 1u;
          n_nx[0] = last_polarity & 1u;
          last_polarity_next = (~last_polarity) & 1u;
        }
        pulse_parity_next = 0;
        zero_count_next = 0;
      } else {
        zero_count_next = (zc + 1) & mask_of(P::kZeroCountWidth);
      }
    }
    p_pipe_0_next = p_nx[0]; p_pipe_1_next = p_nx[1]; p_pipe_2_next = p_nx[2];
    p_pipe_3_next = p_nx[3]; p_pipe_4_next = p_nx[4]; p_pipe_5_next = p_nx[5];
    n_pipe_0_next = n_nx[0]; n_pipe_1_next = n_nx[1]; n_pipe_2_next = n_nx[2];
    n_pipe_3_next = n_nx[3]; n_pipe_4_next = n_nx[4]; n_pipe_5_next = n_nx[5];
    // p_out/n_out are continuous assigns of the post-edge pipe registers.
    p_out = (output_gate_in != 0)
                ? ((p_nx[5] & 1u) ? static_cast<std::uint64_t>(P::kPulseActiveState)
                                  : ((~static_cast<std::uint64_t>(P::kPulseActiveState)) & 1u))
                : ((~static_cast<std::uint64_t>(P::kPulseActiveState)) & 1u);
    n_out = (output_gate_in != 0)
                ? ((n_nx[5] & 1u) ? static_cast<std::uint64_t>(P::kPulseActiveState)
                                  : ((~static_cast<std::uint64_t>(P::kPulseActiveState)) & 1u))
                : ((~static_cast<std::uint64_t>(P::kPulseActiveState)) & 1u);
    zero_count_ = zero_count_next;
    last_polarity_ = last_polarity_next;
    pulse_parity_ = pulse_parity_next;
    p_pipe_0_ = p_pipe_0_next;
    p_pipe_1_ = p_pipe_1_next;
    p_pipe_2_ = p_pipe_2_next;
    p_pipe_3_ = p_pipe_3_next;
    p_pipe_4_ = p_pipe_4_next;
    p_pipe_5_ = p_pipe_5_next;
    n_pipe_0_ = n_pipe_0_next;
    n_pipe_1_ = n_pipe_1_next;
    n_pipe_2_ = n_pipe_2_next;
    n_pipe_3_ = n_pipe_3_next;
    n_pipe_4_ = n_pipe_4_next;
    n_pipe_5_ = n_pipe_5_next;
    this->p_out.write(p_out);
    this->n_out.write(n_out);
  }

  std::uint64_t zero_count_ = 0;
  std::uint64_t last_polarity_ = 0;
  std::uint64_t pulse_parity_ = 0;
  std::uint64_t p_pipe_0_ = 0;
  std::uint64_t p_pipe_1_ = 0;
  std::uint64_t p_pipe_2_ = 0;
  std::uint64_t p_pipe_3_ = 0;
  std::uint64_t p_pipe_4_ = 0;
  std::uint64_t p_pipe_5_ = 0;
  std::uint64_t n_pipe_0_ = 0;
  std::uint64_t n_pipe_1_ = 0;
  std::uint64_t n_pipe_2_ = 0;
  std::uint64_t n_pipe_3_ = 0;
  std::uint64_t n_pipe_4_ = 0;
  std::uint64_t n_pipe_5_ = 0;
};

}  // namespace hdbn_encoder
}  // namespace cbb_sc
