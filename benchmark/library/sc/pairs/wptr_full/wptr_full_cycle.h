// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `wptr_full`.
//
// RTL:      benchmark/library/rtl/wptr_full.sv
// Contract: benchmark/library/contracts/async_fifo_compute_ram_application_0006.json
//
// Cycle-accurate companion with an ASYNCHRONOUS ACTIVE-LOW reset.
//
//   Tn.pre  : wr_en and the synchronized read pointer are sampled, together
//             with the pre-edge full flag used by the increment condition
//   Tn.edge : the next binary/Gray pointer and the full flag both load
//   Tn.post : the binary address (a slice of the pointer register) and the Gray
//             address are driven
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "wptr_full_params.h"

namespace cbb_sc {
namespace wptr_full {

template <typename P = Params>
class WptrFullCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> wr_rst_n{"wr_rst_n"};
  sc_core::sc_in<bool> wr_en{"wr_en"};
  sc_core::sc_in<std::uint64_t> rd_ptr_sync{"rd_ptr_sync"};
  sc_core::sc_out<bool> fifo_full{"fifo_full"};
  sc_core::sc_out<std::uint64_t> wr_bin_addr{"wr_bin_addr"};
  sc_core::sc_out<std::uint64_t> wr_grey_addr{"wr_grey_addr"};

  SC_HAS_PROCESS(WptrFullCycle);
  explicit WptrFullCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << wr_rst_n.neg();
  }

 private:
  void reset_regs() {
    bin_ptr_ = 0;
    grey_ptr_ = 0;
    full_ = false;
  }

  void update_regs() {
    const std::uint64_t increment =
        (wr_en.read() && !full_) ? std::uint64_t{1} : std::uint64_t{0};
    const std::uint64_t next_bin = (bin_ptr_ + increment) & P::kPtrMask;
    const std::uint64_t next_grey = bin_to_gray(next_bin);
    const std::uint64_t target = (rd_ptr_sync.read() & P::kPtrMask) ^ P::kFullMask;
    const bool next_full = next_grey == target;
    bin_ptr_ = next_bin;
    grey_ptr_ = next_grey;
    full_ = next_full;
  }

  void drive_outputs() {
    fifo_full.write(full_);
    wr_bin_addr.write(bin_ptr_ & P::kAddrMask);
    wr_grey_addr.write(grey_ptr_);
  }

  void eval() {
    if (!wr_rst_n.read()) {
      reset_regs();
    } else {
      update_regs();
    }
    drive_outputs();
  }

  std::uint64_t bin_ptr_ = 0;
  std::uint64_t grey_ptr_ = 0;
  bool full_ = false;
};

}  // namespace wptr_full
}  // namespace cbb_sc
