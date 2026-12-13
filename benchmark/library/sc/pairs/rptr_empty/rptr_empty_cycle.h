// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `rptr_empty`.
//
// RTL:      benchmark/library/rtl/rptr_empty.sv
// Contract: benchmark/library/contracts/async_fifo_compute_ram_application_0006.json
//
// Cycle-accurate companion with an ASYNCHRONOUS ACTIVE-LOW reset.
//
//   Tn.pre  : rd_en and the synchronized write pointer are sampled, together
//             with the pre-edge empty flag used by the increment condition
//   Tn.edge : the next binary/Gray pointer and the empty flag both load
//   Tn.post : the binary address (a slice of the pointer register) and the Gray
//             address are driven
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "rptr_empty_params.h"

namespace cbb_sc {
namespace rptr_empty {

template <typename P = Params>
class RptrEmptyCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rd_rst_n{"rd_rst_n"};
  sc_core::sc_in<bool> rd_en{"rd_en"};
  sc_core::sc_in<std::uint64_t> wr_ptr_sync{"wr_ptr_sync"};
  sc_core::sc_out<bool> fifo_empty{"fifo_empty"};
  sc_core::sc_out<std::uint64_t> rd_bin_addr{"rd_bin_addr"};
  sc_core::sc_out<std::uint64_t> rd_grey_addr{"rd_grey_addr"};

  SC_HAS_PROCESS(RptrEmptyCycle);
  explicit RptrEmptyCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rd_rst_n.neg();
  }

 private:
  void reset_regs() {
    bin_ptr_ = 0;
    grey_ptr_ = 0;
    empty_ = true;
  }

  void update_regs() {
    const std::uint64_t increment =
        (rd_en.read() && !empty_) ? std::uint64_t{1} : std::uint64_t{0};
    const std::uint64_t next_bin = (bin_ptr_ + increment) & P::kPtrMask;
    const std::uint64_t next_grey = bin_to_gray(next_bin);
    const bool next_empty = next_grey == (wr_ptr_sync.read() & P::kPtrMask);
    bin_ptr_ = next_bin;
    grey_ptr_ = next_grey;
    empty_ = next_empty;
  }

  void drive_outputs() {
    fifo_empty.write(empty_);
    rd_bin_addr.write(bin_ptr_ & P::kAddrMask);
    rd_grey_addr.write(grey_ptr_);
  }

  void eval() {
    if (!rd_rst_n.read()) {
      reset_regs();
    } else {
      update_regs();
    }
    drive_outputs();
  }

  std::uint64_t bin_ptr_ = 0;
  std::uint64_t grey_ptr_ = 0;
  bool empty_ = true;
};

}  // namespace rptr_empty
}  // namespace cbb_sc
