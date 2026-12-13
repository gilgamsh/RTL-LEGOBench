// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `sync_fifo`.
//
// RTL:      benchmark/library/rtl/sync_fifo.sv
// Contract: benchmark/library/contracts/async_fifo_compute_ram_application_0006.json
//
// Cycle-accurate companion. The RTL is a combinational next-state block plus
// two clocked blocks with an ASYNCHRONOUS ACTIVE-HIGH reset:
//
//   Tn.pre  : push/pop and the pre-edge pointers are sampled
//   Tn.edge : fifo_mem[wr_ptr] stores, then both pointers advance
//   Tn.post : pop_data_o = fifo_mem[rd_ptr] (combinational) and full/empty are
//             recomputed from the post-edge pointers
#pragma once

#include <systemc>

#include <cstdint>
#include <vector>

#include "../../common/cbb_sc_common.h"
#include "sync_fifo_params.h"

namespace cbb_sc {
namespace sync_fifo {

template <typename P = Params>
class SyncFifoCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> reset{"reset"};
  sc_core::sc_in<bool> push_i{"push_i"};
  sc_core::sc_in<std::uint64_t> push_data_i{"push_data_i"};
  sc_core::sc_in<bool> pop_i{"pop_i"};
  sc_core::sc_out<std::uint64_t> pop_data_o{"pop_data_o"};
  sc_core::sc_out<bool> full_o{"full_o"};
  sc_core::sc_out<bool> empty_o{"empty_o"};

  SC_HAS_PROCESS(SyncFifoCycle);
  explicit SyncFifoCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name), mem_(static_cast<std::size_t>(P::kDepth), 0) {
    SC_METHOD(eval);
    sensitive << clk.pos() << reset.pos();
  }

 private:
  void reset_regs() {
    rd_ptr_ = 0;
    wr_ptr_ = 0;
    mem_.assign(static_cast<std::size_t>(P::kDepth), 0);
  }

  void compute_comb() {
    push_ = push_i.read();
    pop_ = pop_i.read();
    push_data_ = push_data_i.read() & P::kDataMask;
  }

  void update_regs() {
    const std::uint64_t prev_rd = rd_ptr_;
    const std::uint64_t prev_wr = wr_ptr_;
    if (push_) {
      mem_[static_cast<std::size_t>(prev_wr & P::kIndexMask)] = push_data_;
    }
    std::uint64_t next_rd = prev_rd;
    std::uint64_t next_wr = prev_wr;
    if (push_ && pop_) {
      next_wr = prev_wr + 1;
      next_rd = prev_rd + 1;
    } else if (push_) {
      next_wr = prev_wr + 1;
    } else if (pop_) {
      next_rd = prev_rd + 1;
    }
    rd_ptr_ = next_rd & P::kPtrMask;
    wr_ptr_ = next_wr & P::kPtrMask;
  }

  void drive_outputs() {
    pop_data_o.write(mem_[static_cast<std::size_t>(rd_ptr_ & P::kIndexMask)]);
    empty_o.write(wr_ptr_ == rd_ptr_);
    full_o.write(((wr_ptr_ >> P::kPtrW) != (rd_ptr_ >> P::kPtrW)) &&
                 ((wr_ptr_ & P::kIndexMask) == (rd_ptr_ & P::kIndexMask)));
  }

  void eval() {
    if (reset.read()) {
      reset_regs();
      drive_outputs();
      return;
    }
    compute_comb();
    update_regs();
    drive_outputs();
  }

  bool push_ = false;
  bool pop_ = false;
  std::uint64_t push_data_ = 0;
  std::uint64_t rd_ptr_ = 0;
  std::uint64_t wr_ptr_ = 0;
  std::vector<std::uint64_t> mem_;
};

}  // namespace sync_fifo
}  // namespace cbb_sc
