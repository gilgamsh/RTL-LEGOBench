// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `coeff_ram`.
//
// RTL: benchmark/library/rtl/coeff_ram.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "coeff_ram_params.h"

namespace cbb_sc {
namespace coeff_ram {

template <typename P = Params>
class CoeffRamCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<std::uint64_t> addr{"addr"};
  sc_core::sc_out<std::uint64_t> data_out{"data_out"};

  SC_HAS_PROCESS(CoeffRamCycle);
  explicit CoeffRamCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
    sensitive << clk.pos();
  }

 private:
  void eval() {
    const std::uint64_t addr = this->addr.read();
    const std::uint64_t data_out_reg = data_out_reg_;
    std::uint64_t data_out_reg_next = data_out_reg;
    std::uint64_t data_out = 0;
    // The RTL has no write port: mem is only ever set by the initial block to
    // DATA_WIDTH'(i + 1), so the memory is a constant table and the read is
    // simply a registered addr + 1.
    data_out_reg_next = (addr & mask_of(P::kAddrWidth)) + 1;
    data_out = data_out_reg_next;
    data_out_reg_ = data_out_reg_next;
    this->data_out.write(data_out);
  }

  std::uint64_t data_out_reg_ = 0;
};

}  // namespace coeff_ram
}  // namespace cbb_sc
