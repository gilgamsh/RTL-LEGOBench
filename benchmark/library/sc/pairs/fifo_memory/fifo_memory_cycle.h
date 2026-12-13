// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `fifo_memory`.
//
// RTL:      benchmark/library/rtl/fifo_memory.sv
// Contract: benchmark/library/contracts/async_fifo_compute_ram_application_0006.json
//
// Cycle-accurate companion. The RTL has two clocked blocks and no reset; with
// both clocks tied together that is a single posedge eval:
//
//   Tn.pre  : inputs sampled at the posedge
//   Tn.edge : the read port captures the PRE-edge memory word, then the write
//             port stores (non-blocking assignments both sides)
//   Tn.post : o_rd_data drives the read register
//
// There is no reset in the RTL, so r_rd_data_ is deliberately left at its
// zero-initialised value; the co-simulation skips the window before the first
// read completes.
#pragma once

#include <systemc>

#include <cstdint>
#include <vector>

#include "../../common/cbb_sc_common.h"
#include "fifo_memory_params.h"

namespace cbb_sc {
namespace fifo_memory {

template <typename P = Params>
class FifoMemoryCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> i_wr_clk_en{"i_wr_clk_en"};
  sc_core::sc_in<bool> i_wr_full{"i_wr_full"};
  sc_core::sc_in<std::uint64_t> i_wr_addr{"i_wr_addr"};
  sc_core::sc_in<std::uint64_t> i_wr_data{"i_wr_data"};
  sc_core::sc_in<bool> i_rd_clk_en{"i_rd_clk_en"};
  sc_core::sc_in<std::uint64_t> i_rd_addr{"i_rd_addr"};
  sc_core::sc_out<std::uint64_t> o_rd_data{"o_rd_data"};

  SC_HAS_PROCESS(FifoMemoryCycle);
  explicit FifoMemoryCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name), mem_(static_cast<std::size_t>(P::kDepth), 0) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

 private:
  void compute_comb() {
    wr_en_ = i_wr_clk_en.read();
    wr_full_ = i_wr_full.read();
    wr_addr_ = i_wr_addr.read() & P::kAddrMask;
    wr_data_ = i_wr_data.read() & P::kDataMask;
    rd_en_ = i_rd_clk_en.read();
    rd_addr_ = i_rd_addr.read() & P::kAddrMask;
  }

  void update_regs() {
    // Non-blocking on both ports: the read samples the pre-edge memory word.
    const std::uint64_t next_rd =
        rd_en_ ? mem_[static_cast<std::size_t>(rd_addr_)] : rd_data_;
    if (wr_en_ && !wr_full_) {
      mem_[static_cast<std::size_t>(wr_addr_)] = wr_data_;
    }
    rd_data_ = next_rd;
  }

  void drive_outputs() { o_rd_data.write(rd_data_); }

  void eval() {
    compute_comb();
    update_regs();
    drive_outputs();
  }

  bool wr_en_ = false;
  bool wr_full_ = false;
  std::uint64_t wr_addr_ = 0;
  std::uint64_t wr_data_ = 0;
  bool rd_en_ = false;
  std::uint64_t rd_addr_ = 0;
  std::uint64_t rd_data_ = 0;
  std::vector<std::uint64_t> mem_;
};

}  // namespace fifo_memory
}  // namespace cbb_sc
