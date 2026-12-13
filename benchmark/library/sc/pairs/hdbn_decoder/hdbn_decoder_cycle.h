// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `hdbn_decoder`.
//
// RTL: benchmark/library/rtl/hdbn_decoder.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "hdbn_decoder_params.h"

namespace cbb_sc {
namespace hdbn_decoder {

template <typename P = Params>
class HdbnDecoderCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk_in{"clk_in"};
  sc_core::sc_in<bool> reset_in{"reset_in"};
  sc_core::sc_in<std::uint64_t> clk_enable_in{"clk_enable_in"};
  sc_core::sc_in<std::uint64_t> p_in{"p_in"};
  sc_core::sc_in<std::uint64_t> n_in{"n_in"};
  sc_core::sc_out<std::uint64_t> data_out{"data_out"};
  sc_core::sc_out<std::uint64_t> code_error_out{"code_error_out"};

  SC_HAS_PROCESS(HdbnDecoderCycle);
  explicit HdbnDecoderCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk_in.pos() << reset_in.pos();
  }

 private:
  void eval() {
    const std::uint64_t reset_in = this->reset_in.read() ? 1u : 0u;
    const std::uint64_t clk_enable_in = this->clk_enable_in.read();
    const std::uint64_t p_in = this->p_in.read();
    const std::uint64_t n_in = this->n_in.read();
    const std::uint64_t zero_count = zero_count_;
    const std::uint64_t last_polarity = last_polarity_;
    const std::uint64_t have_pulse = have_pulse_;
    const std::uint64_t code_error_out = code_error_out_;
    const std::uint64_t data_pipe_0 = data_pipe_0_;
    const std::uint64_t data_pipe_1 = data_pipe_1_;
    const std::uint64_t data_pipe_2 = data_pipe_2_;
    const std::uint64_t data_pipe_3 = data_pipe_3_;
    const std::uint64_t data_pipe_4 = data_pipe_4_;
    const std::uint64_t data_pipe_5 = data_pipe_5_;
    std::uint64_t zero_count_next = zero_count;
    std::uint64_t last_polarity_next = last_polarity;
    std::uint64_t have_pulse_next = have_pulse;
    std::uint64_t code_error_out_next = code_error_out;
    std::uint64_t data_pipe_0_next = data_pipe_0;
    std::uint64_t data_pipe_1_next = data_pipe_1;
    std::uint64_t data_pipe_2_next = data_pipe_2;
    std::uint64_t data_pipe_3_next = data_pipe_3;
    std::uint64_t data_pipe_4_next = data_pipe_4;
    std::uint64_t data_pipe_5_next = data_pipe_5;
    std::uint64_t data_out = 0;
    const std::uint64_t dp[6] = {data_pipe_0, data_pipe_1, data_pipe_2,
                                 data_pipe_3, data_pipe_4, data_pipe_5};
    std::uint64_t dp_nx[6];
    for (int i = 0; i < 6; ++i) dp_nx[i] = dp[i];
    const std::uint64_t zc = zero_count & mask_of(P::kZeroCountWidth);
    const std::uint64_t p_active = (p_in == static_cast<std::uint64_t>(P::kPulseActiveState)) ? 1u : 0u;
    const std::uint64_t n_active = (n_in == static_cast<std::uint64_t>(P::kPulseActiveState)) ? 1u : 0u;
    const std::uint64_t pulse_present = p_active ^ n_active;
    const std::uint64_t pulse_polarity = p_active;

    if (reset_in != 0) {
      zero_count_next = 0;
      last_polarity_next = 0;
      have_pulse_next = 0;
      code_error_out_next = 0;
      for (int i = 0; i < 6; ++i) dp_nx[i] = 0;
    } else if (clk_enable_in != 0) {
      for (int i = 5; i > 0; --i) dp_nx[i] = dp[i - 1];
      dp_nx[0] = 0;
      code_error_out_next = 0;
      if ((p_active != 0) && (n_active != 0)) {
        code_error_out_next = 1;
        zero_count_next = 0;
      } else if (pulse_present != 0) {
        if (have_pulse == 0) {
          dp_nx[0] = 1;
        } else if (pulse_polarity == last_polarity) {
          // A repeated polarity is a legal V only at the HDBn boundary.
          if (zc == static_cast<std::uint64_t>(P::kEncoderType)) {
            dp_nx[0] = 0;
          } else if (zc == static_cast<std::uint64_t>(P::kEncoderType - 1)) {
            dp_nx[P::kEncoderType] = 0;  // remove the balance pulse
            dp_nx[0] = 0;
          } else {
            code_error_out_next = 1;
            dp_nx[0] = 0;
          }
        } else {
          dp_nx[0] = 1;
        }
        last_polarity_next = pulse_polarity;
        have_pulse_next = 1;
        zero_count_next = 0;
      } else if ((have_pulse != 0) &&
                 (zc == static_cast<std::uint64_t>(P::kEncoderType))) {
        code_error_out_next = 1;
      } else if (zc < static_cast<std::uint64_t>(P::kEncoderType + 1)) {
        zero_count_next = (zc + 1) & mask_of(P::kZeroCountWidth);
      }
    }
    data_pipe_0_next = dp_nx[0]; data_pipe_1_next = dp_nx[1]; data_pipe_2_next = dp_nx[2];
    data_pipe_3_next = dp_nx[3]; data_pipe_4_next = dp_nx[4]; data_pipe_5_next = dp_nx[5];
    // data_out is a continuous assign of the post-edge pipe register.
    data_out = dp_nx[5];
    zero_count_ = zero_count_next;
    last_polarity_ = last_polarity_next;
    have_pulse_ = have_pulse_next;
    code_error_out_ = code_error_out_next;
    data_pipe_0_ = data_pipe_0_next;
    data_pipe_1_ = data_pipe_1_next;
    data_pipe_2_ = data_pipe_2_next;
    data_pipe_3_ = data_pipe_3_next;
    data_pipe_4_ = data_pipe_4_next;
    data_pipe_5_ = data_pipe_5_next;
    this->data_out.write(data_out);
    this->code_error_out.write(code_error_out_next);
  }

  std::uint64_t zero_count_ = 0;
  std::uint64_t last_polarity_ = 0;
  std::uint64_t have_pulse_ = 0;
  std::uint64_t code_error_out_ = 0;
  std::uint64_t data_pipe_0_ = 0;
  std::uint64_t data_pipe_1_ = 0;
  std::uint64_t data_pipe_2_ = 0;
  std::uint64_t data_pipe_3_ = 0;
  std::uint64_t data_pipe_4_ = 0;
  std::uint64_t data_pipe_5_ = 0;
};

}  // namespace hdbn_decoder
}  // namespace cbb_sc
