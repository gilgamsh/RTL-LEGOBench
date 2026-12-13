// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `weight_stationary_pe`.
//
// RTL: benchmark/library/rtl/weight_stationary_pe.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "weight_stationary_pe_params.h"

namespace cbb_sc {
namespace weight_stationary_pe {

template <typename P = Params>
class WeightStationaryPeCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> reset{"reset"};
  sc_core::sc_in<std::uint64_t> load_weight{"load_weight"};
  sc_core::sc_in<std::uint64_t> valid{"valid"};
  sc_core::sc_in<std::uint64_t> input_in{"input_in"};
  sc_core::sc_in<std::uint64_t> weight{"weight"};
  sc_core::sc_in<std::uint64_t> psum_in{"psum_in"};
  sc_core::sc_out<std::uint64_t> input_out{"input_out"};
  sc_core::sc_out<std::uint64_t> psum_out{"psum_out"};

  SC_HAS_PROCESS(WeightStationaryPeCycle);
  explicit WeightStationaryPeCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
    sensitive << clk.pos() << reset.neg();
  }

 private:
  void eval() {
    const std::uint64_t reset = this->reset.read() ? 1u : 0u;
    const std::uint64_t load_weight = this->load_weight.read();
    const std::uint64_t valid = this->valid.read();
    const std::uint64_t input_in = this->input_in.read();
    const std::uint64_t weight = this->weight.read();
    const std::uint64_t psum_in = this->psum_in.read();
    const std::uint64_t weight_reg = weight_reg_;
    const std::uint64_t input_out_reg = input_out_reg_;
    const std::uint64_t psum_out_reg = psum_out_reg_;
    std::uint64_t weight_reg_next = weight_reg;
    std::uint64_t input_out_reg_next = input_out_reg;
    std::uint64_t psum_out_reg_next = psum_out_reg;
    std::uint64_t input_out = 0;
    std::uint64_t psum_out = 0;
    if (reset != 0) {
      weight_reg_next = 0;
      input_out_reg_next = 0;
      psum_out_reg_next = 0;
    } else {
      weight_reg_next = (load_weight != 0) ? (weight & mask_of(P::kDataWidth)) : weight_reg;
      if (valid != 0) {
        // Unsigned modulo 2**DATA_WIDTH: both the product and the sum wrap.
        const std::uint64_t product = (input_in * weight_reg) & mask_of(P::kDataWidth);
        psum_out_reg_next = (psum_in + product) & mask_of(P::kDataWidth);
        input_out_reg_next = input_in & mask_of(P::kDataWidth);
      } else {
        psum_out_reg_next = psum_out_reg;
        input_out_reg_next = input_out_reg;
      }
    }
    input_out = input_out_reg_next;
    psum_out = psum_out_reg_next;
    weight_reg_ = weight_reg_next;
    input_out_reg_ = input_out_reg_next;
    psum_out_reg_ = psum_out_reg_next;
    this->input_out.write(input_out);
    this->psum_out.write(psum_out);
  }

  std::uint64_t weight_reg_ = 0;
  std::uint64_t input_out_reg_ = 0;
  std::uint64_t psum_out_reg_ = 0;
};

}  // namespace weight_stationary_pe
}  // namespace cbb_sc
