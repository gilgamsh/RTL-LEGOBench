// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `noobs_cpu_ifetch` (module `ifetch`).
//
// RTL: benchmark/library/rtl/noobs_cpu_ifetch.v
//
// Cycle-accurate companion. Two RTL details are modelled literally:
//
//   * both `always @(posedge clk)` blocks check `reset_` *inside* the clocked
//     block, so this is a synchronous reset, not an asynchronous one — unlike
//     every other module in this library;
//   * `inst` is combinational (`ifetch_en ? inst_i : inst_reg`), so a fetch
//     cycle forwards the instruction straight through to `inst_reg`, and the
//     gated-off cycles hold the last one.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "noobs_cpu_ifetch_params.h"

namespace cbb_sc {
namespace noobs_cpu_ifetch {

template <typename P = Params>
class IfetchCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> reset{"reset_"};
  sc_core::sc_in<bool> branch{"branch"};
  sc_core::sc_in<std::uint64_t> ret_addr{"ret_addr"};
  sc_core::sc_in<bool> ret_addr_en{"ret_addr_en"};
  sc_core::sc_in<bool> ifetch_en{"ifetch_en"};
  sc_core::sc_in<std::uint64_t> inst_i{"inst_i"};
  sc_core::sc_in<std::uint64_t> tgt_addr{"tgt_addr"};
  sc_core::sc_out<std::uint64_t> inst_o{"inst_o"};
  sc_core::sc_out<bool> idecode_en{"idecode_en"};
  sc_core::sc_out<std::uint64_t> inst_addr{"inst_addr"};
  sc_core::sc_out<std::uint64_t> next_addr{"next_addr"};

  SC_HAS_PROCESS(IfetchCycle);
  explicit IfetchCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

 private:
  void eval() {
    // Synchronous reset: the RTL samples reset_ inside the clocked block.
    if (!reset.read()) {
      pc_ = 0;
      inst_reg_ = 0;
      idecode_en_ = false;
    } else {
      const std::uint64_t pc = pc_ & P::kAddrMask;
      const std::uint64_t next = (pc + 1) & P::kAddrMask;
      const bool fetch_en = ifetch_en.read();
      const bool branch_taken = branch.read();

      std::uint64_t pc_next = pc;
      if (fetch_en) {
        if (branch_taken) {
          pc_next = (tgt_addr.read() + 1) & P::kAddrMask;
        } else if (ret_addr_en.read()) {
          pc_next = ret_addr.read() & P::kAddrMask;
        } else {
          pc_next = next;
        }
      }
      // `inst` is combinational: a fetch cycle passes inst_i straight through.
      const std::uint64_t inst =
          fetch_en ? (inst_i.read() & P::kInstMask) : inst_reg_;

      pc_ = pc_next;
      inst_reg_ = inst;
      idecode_en_ = fetch_en;
    }
    drive_outputs();
  }

  void drive_outputs() {
    // inst_addr uses the pre-edge PC, which the RTL leaves unregistered.
    const std::uint64_t pc = pc_ & P::kAddrMask;
    inst_addr.write((branch.read() ? tgt_addr.read() : pc) & P::kAddrMask);
    next_addr.write((pc + 1) & P::kAddrMask);
    inst_o.write(inst_reg_);
    idecode_en.write(idecode_en_);
  }

  std::uint64_t pc_ = 0;
  std::uint64_t inst_reg_ = 0;
  bool idecode_en_ = false;
};

}  // namespace noobs_cpu_ifetch
}  // namespace cbb_sc
