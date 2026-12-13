// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `jpeg_runlength_stage1`.
//
// RTL:      benchmark/library/rtl/jpeg_runlength_stage1.sv
// Contract: benchmark/library/contracts/jpeg_runlength_enc_0001.json
//
// Cycle-accurate companion. One `eval` per posedge, mirroring the RTL's single
// always_ff block:
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only
//   Tn.post : outputs are driven from the post-edge registers
//
// `enable_in` low freezes the stage. Reset is synchronous active-high.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "jpeg_runlength_stage1_params.h"

namespace cbb_sc {
namespace jpeg_runlength_stage1 {

template <typename P = Params>
class JpegRunlengthStage1Cycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk_in{"clk_in"};
  sc_core::sc_in<bool> reset_in{"reset_in"};
  sc_core::sc_in<bool> enable_in{"enable_in"};
  sc_core::sc_in<bool> go_in{"go_in"};
  sc_core::sc_in<std::uint64_t> din_in{"din_in"};
  sc_core::sc_out<std::uint64_t> rlen_out{"rlen_out"};
  sc_core::sc_out<std::uint64_t> size_out{"size_out"};
  sc_core::sc_out<std::uint64_t> amp_out{"amp_out"};
  sc_core::sc_out<bool> den_out{"den_out"};
  sc_core::sc_out<bool> dcterm_out{"dcterm_out"};

  SC_HAS_PROCESS(JpegRunlengthStage1Cycle);
  explicit JpegRunlengthStage1Cycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk_in.pos();
  }

 private:
  void reset() {
    block_pos_ = 0;
    zero_run_ = 0;
    rlen_out_ = 0;
    size_out_ = 0;
    amp_out_ = 0;
    den_out_ = false;
    dcterm_out_ = false;
  }

  void update_regs() {
    if (!enable_in.read()) {
      return;  // frozen: every register holds
    }
    // The RTL clears every output symbol first, then overrides.
    std::uint64_t n_rlen = 0, n_size = 0, n_amp = 0;
    bool n_den = false, n_dcterm = false;
    std::uint64_t n_block = block_pos_, n_zero = zero_run_;
    const std::uint64_t din = din_in.read() & P::kCoeffMask;
    if (go_in.read()) {
      n_block = 0;
      n_zero = 0;
      n_size = static_cast<std::uint64_t>(P::coefficient_size(din));
      n_amp = din;
      n_den = true;
      n_dcterm = true;
    } else {
      if (block_pos_ != P::kLastBlockPos) n_block = block_pos_ + 1;
      if (din == 0) {
        if (zero_run_ == P::kZrlZeroRun) {
          n_rlen = P::kZrlZeroRun;  // ZRL
          n_zero = 0;
          n_den = true;
        } else if (block_pos_ == P::kEobBlockPos) {
          n_zero = 0;  // EOB
          n_den = true;
        } else {
          n_zero = zero_run_ + 1;
        }
      } else {
        n_rlen = zero_run_;
        n_size = static_cast<std::uint64_t>(P::coefficient_size(din));
        n_amp = din;
        n_zero = 0;
        n_den = true;
      }
    }
    block_pos_ = n_block & P::kBlockPosMask;
    zero_run_ = n_zero & P::kSymbolMask;
    rlen_out_ = n_rlen & P::kSymbolMask;
    size_out_ = n_size & P::kSymbolMask;
    amp_out_ = n_amp & P::kCoeffMask;
    den_out_ = n_den;
    dcterm_out_ = n_dcterm;
  }

  void drive_outputs() {
    rlen_out.write(rlen_out_);
    size_out.write(size_out_);
    amp_out.write(amp_out_);
    den_out.write(den_out_);
    dcterm_out.write(dcterm_out_);
  }

  void eval() {
    if (reset_in.read()) {
      reset();
      drive_outputs();
      return;
    }
    update_regs();
    drive_outputs();
  }

  std::uint64_t block_pos_ = 0;
  std::uint64_t zero_run_ = 0;
  std::uint64_t rlen_out_ = 0;
  std::uint64_t size_out_ = 0;
  std::uint64_t amp_out_ = 0;
  bool den_out_ = false;
  bool dcterm_out_ = false;
};

}  // namespace jpeg_runlength_stage1
}  // namespace cbb_sc
