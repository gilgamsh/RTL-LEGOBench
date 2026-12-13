// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `jpeg_runlength_rzs`.
//
// RTL:      benchmark/library/rtl/jpeg_runlength_rzs.sv
// Contract: benchmark/library/contracts/jpeg_runlength_enc_0001.json
//
// Cycle-accurate companion. One `eval` per posedge, mirroring the RTL's single
// always_ff block:
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every output register is written from pre-edge values only
//   Tn.post : outputs are driven from the post-edge registers
//
// `enable_in` low freezes the stage (outputs hold), matching the contract's
// "freeze and accept no coefficient while low". Reset is synchronous
// active-high.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "jpeg_runlength_rzs_params.h"

namespace cbb_sc {
namespace jpeg_runlength_rzs {

template <typename P = Params>
class JpegRunlengthRzsCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk_in{"clk_in"};
  sc_core::sc_in<bool> reset_in{"reset_in"};
  sc_core::sc_in<bool> enable_in{"enable_in"};
  sc_core::sc_in<std::uint64_t> rlen_in{"rlen_in"};
  sc_core::sc_in<std::uint64_t> size_in{"size_in"};
  sc_core::sc_in<std::uint64_t> amp_in{"amp_in"};
  sc_core::sc_in<bool> den_in{"den_in"};
  sc_core::sc_in<bool> dc_in{"dc_in"};
  sc_core::sc_out<std::uint64_t> rlen_out{"rlen_out"};
  sc_core::sc_out<std::uint64_t> size_out{"size_out"};
  sc_core::sc_out<std::uint64_t> amp_out{"amp_out"};
  sc_core::sc_out<bool> den_out{"den_out"};
  sc_core::sc_out<bool> dc_out{"dc_out"};

  SC_HAS_PROCESS(JpegRunlengthRzsCycle);
  explicit JpegRunlengthRzsCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk_in.pos();
  }

 private:
  void reset() {
    rlen_out_ = 0;
    size_out_ = 0;
    amp_out_ = 0;
    den_out_ = false;
    dc_out_ = false;
  }

  void update_regs() {
    if (enable_in.read()) {
      rlen_out_ = rlen_in.read() & P::kSymbolMask;
      size_out_ = size_in.read() & P::kSymbolMask;
      amp_out_ = amp_in.read() & P::kCoeffMask;
      den_out_ = den_in.read();
      dc_out_ = dc_in.read();
    }
    // enable_in low: every register holds its value.
  }

  void drive_outputs() {
    rlen_out.write(rlen_out_);
    size_out.write(size_out_);
    amp_out.write(amp_out_);
    den_out.write(den_out_);
    dc_out.write(dc_out_);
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

  std::uint64_t rlen_out_ = 0;
  std::uint64_t size_out_ = 0;
  std::uint64_t amp_out_ = 0;
  bool den_out_ = false;
  bool dc_out_ = false;
};

}  // namespace jpeg_runlength_rzs
}  // namespace cbb_sc
