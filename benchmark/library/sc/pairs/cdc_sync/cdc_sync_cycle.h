// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `cdc_sync`.
//
// RTL:      benchmark/library/rtl/cdc_sync.sv
// Contract: none.
//
// Cycle-accurate companion. One `eval` per posedge, mirroring the RTL's
// register-transfer order:
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only
//   Tn.post : outputs are driven from the post-edge registers
//
// The RTL has an asynchronous active-low reset (`negedge rstn`), modelled by the
// `rstn.neg()` sensitivity.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "cdc_sync_params.h"

namespace cbb_sc {
namespace cdc_sync {

template <typename P = Params>
class CdcSyncCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rstn{"rstn"};
  sc_core::sc_in<bool> i_sig{"i_sig"};
  sc_core::sc_out<bool> o_sig_sync{"o_sig_sync"};

  SC_HAS_PROCESS(CdcSyncCycle);
  explicit CdcSyncCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rstn.neg();
  }

 private:
  void reset() { sync_ff_.fill(false); }

  // Combinational wires from the pre-edge inputs (Tn.pre).
  void compute_comb() { next_in_ = i_sig.read(); }

  // Every register is written from pre-edge values (Tn.edge).
  void update_regs() {
    const std::array<bool, P::kStages> prev = sync_ff_;
    sync_ff_[0] = next_in_;
    for (int i = 1; i < P::kStages; ++i) {
      sync_ff_[static_cast<std::size_t>(i)] = prev[static_cast<std::size_t>(i - 1)];
    }
  }

  // Outputs are driven from the post-edge registers (Tn.post).
  void drive_outputs() {
    o_sig_sync.write(sync_ff_[static_cast<std::size_t>(P::kStages - 1)]);
  }

  void eval() {
    if (!rstn.read()) {
      reset();
      drive_outputs();
      return;
    }
    compute_comb();
    update_regs();
    drive_outputs();
  }

  bool next_in_ = false;
  std::array<bool, P::kStages> sync_ff_{};
};

}  // namespace cdc_sync
}  // namespace cbb_sc
