// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `noobs_cpu_reg_file`.
//
// RTL: benchmark/library/rtl/noobs_cpu_defines.vh
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "noobs_cpu_reg_file_params.h"

namespace cbb_sc {
namespace noobs_cpu_reg_file {

template <typename P = Params>
class RegFileCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> reset_{"reset_"};
  sc_core::sc_in<std::uint64_t> rd_sel_0{"rd_sel_0"};
  sc_core::sc_in<std::uint64_t> rd_en_0{"rd_en_0"};
  sc_core::sc_in<std::uint64_t> rd_sel_1{"rd_sel_1"};
  sc_core::sc_in<std::uint64_t> rd_en_1{"rd_en_1"};
  sc_core::sc_in<std::uint64_t> wr_sel{"wr_sel"};
  sc_core::sc_in<std::uint64_t> wr_en{"wr_en"};
  sc_core::sc_in<std::uint64_t> wr_data{"wr_data"};
  sc_core::sc_out<std::uint64_t> reg0{"reg0"};
  sc_core::sc_out<std::uint64_t> reg1{"reg1"};
  sc_core::sc_out<std::uint64_t> reg2{"reg2"};
  sc_core::sc_out<std::uint64_t> reg3{"reg3"};
  sc_core::sc_out<std::uint64_t> rd_data_0{"rd_data_0"};
  sc_core::sc_out<std::uint64_t> rd_data_1{"rd_data_1"};

  SC_HAS_PROCESS(RegFileCycle);
  explicit RegFileCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << reset_.neg();
  }

 private:
  void eval() {
    const std::uint64_t reset_ = this->reset_.read() ? 1u : 0u;
    const std::uint64_t rd_sel_0 = this->rd_sel_0.read();
    const std::uint64_t rd_en_0 = this->rd_en_0.read();
    const std::uint64_t rd_sel_1 = this->rd_sel_1.read();
    const std::uint64_t rd_en_1 = this->rd_en_1.read();
    const std::uint64_t wr_sel = this->wr_sel.read();
    const std::uint64_t wr_en = this->wr_en.read();
    const std::uint64_t wr_data = this->wr_data.read();
    const std::uint64_t reg0 = reg0_;
    const std::uint64_t reg1 = reg1_;
    const std::uint64_t reg2 = reg2_;
    const std::uint64_t reg3 = reg3_;
    const std::uint64_t rd_data_0 = rd_data_0_;
    const std::uint64_t rd_data_1 = rd_data_1_;
    std::uint64_t reg0_next = reg0;
    std::uint64_t reg1_next = reg1;
    std::uint64_t reg2_next = reg2;
    std::uint64_t reg3_next = reg3;
    std::uint64_t rd_data_0_next = rd_data_0;
    std::uint64_t rd_data_1_next = rd_data_1;
    const std::uint64_t regs[4] = {reg0, reg1, reg2, reg3};

    // ---- combinational read ports.  A same-cycle read/write of the same
    // register forwards wr_data (RAW hazard avoidance).
    auto read_port = [&](std::uint64_t sel, std::uint64_t en) -> std::uint64_t {
      if ((en != 0) && (wr_en != 0) && (sel == wr_sel)) {
        return wr_data & mask_of(P::kRegWidth);
      }
      if (en != 0) {
        // casez(sel) over 3-bit constants; sel is 2 bits, so 0..3 all match.
        return regs[sel & 3u] & mask_of(P::kRegWidth);
      }
      return 0;
    };
    const std::uint64_t rd0_nx = read_port(rd_sel_0, rd_en_0);
    const std::uint64_t rd1_nx = read_port(rd_sel_1, rd_en_1);

    // ---- sequential
    if (reset_ == 0) {
      reg0_next = 0; reg1_next = 0; reg2_next = 0; reg3_next = 0;
    } else if (wr_en != 0) {
      reg0_next = reg0; reg1_next = reg1; reg2_next = reg2; reg3_next = reg3;
      switch (wr_sel & 3u) {
        case 0: reg0_next = wr_data & mask_of(P::kRegWidth); break;
        case 1: reg1_next = wr_data & mask_of(P::kRegWidth); break;
        case 2: reg2_next = wr_data & mask_of(P::kRegWidth); break;
        case 3: reg3_next = wr_data & mask_of(P::kRegWidth); break;
        default: break;
      }
    }
    // The read data registers have no reset: they always capture *_next.
    rd_data_0_next = rd0_nx;
    rd_data_1_next = rd1_nx;
    reg0_ = reg0_next;
    reg1_ = reg1_next;
    reg2_ = reg2_next;
    reg3_ = reg3_next;
    rd_data_0_ = rd_data_0_next;
    rd_data_1_ = rd_data_1_next;
    this->reg0.write(reg0_next);
    this->reg1.write(reg1_next);
    this->reg2.write(reg2_next);
    this->reg3.write(reg3_next);
    this->rd_data_0.write(rd_data_0_next);
    this->rd_data_1.write(rd_data_1_next);
  }

  std::uint64_t reg0_ = 0;
  std::uint64_t reg1_ = 0;
  std::uint64_t reg2_ = 0;
  std::uint64_t reg3_ = 0;
  std::uint64_t rd_data_0_ = 0;
  std::uint64_t rd_data_1_ = 0;
};

}  // namespace noobs_cpu_reg_file
}  // namespace cbb_sc
