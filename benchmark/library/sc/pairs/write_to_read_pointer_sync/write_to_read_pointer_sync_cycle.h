// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `write_to_read_pointer_sync`.
//
// RTL:      benchmark/library/rtl/write_to_read_pointer_sync.sv
// Contract: benchmark/library/contracts/async_fifo_compute_ram_application_0006.json
//
// Cycle-accurate companion with an ASYNCHRONOUS ACTIVE-LOW reset.
//
//   Tn.pre  : the incoming Gray pointer is sampled
//   Tn.edge : stage 0 takes the input and stage 1 takes the PRE-edge stage 0
//   Tn.post : o_wr_ptr_sync drives stage 1
#pragma once

#include <systemc>

#include <array>
#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "write_to_read_pointer_sync_params.h"

namespace cbb_sc {
namespace write_to_read_pointer_sync {

template <typename P = Params>
class WriteToReadPointerSyncCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst_n{"rst_n"};
  sc_core::sc_in<std::uint64_t> wr_grey_addr{"wr_grey_addr"};
  sc_core::sc_out<std::uint64_t> wr_ptr_sync{"wr_ptr_sync"};

  SC_HAS_PROCESS(WriteToReadPointerSyncCycle);
  explicit WriteToReadPointerSyncCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst_n.neg();
  }

 private:
  void update_regs() {
    const std::array<std::uint64_t, P::kLatency> prev = pipe_;
    pipe_[0] = wr_grey_addr.read() & P::kPtrMask;
    for (int i = 1; i < P::kLatency; ++i) {
      pipe_[static_cast<std::size_t>(i)] = prev[static_cast<std::size_t>(i - 1)];
    }
  }

  void eval() {
    if (!rst_n.read()) {
      pipe_.fill(0);
    } else {
      update_regs();
    }
    wr_ptr_sync.write(pipe_[static_cast<std::size_t>(P::kLatency - 1)]);
  }

  std::array<std::uint64_t, P::kLatency> pipe_{};
};

}  // namespace write_to_read_pointer_sync
}  // namespace cbb_sc
