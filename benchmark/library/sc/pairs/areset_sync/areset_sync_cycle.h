// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `areset_sync`.
//
// RTL:      benchmark/library/rtl/areset_sync.sv
// Contract: none.
//
// Cycle-accurate companion. `reset = i_rst_async ^ RST_POL` is a continuous
// assign in the RTL and the always block is sensitive to `negedge reset`. The
// pair instantiates RST_POL=0, so that arm is `negedge i_rst_async` and is the
// sensitivity modelled here.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "areset_sync_params.h"

namespace cbb_sc {
namespace areset_sync {

template <typename P = Params>
class AresetSyncCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> i_rst_async{"i_rst_async"};
  sc_core::sc_out<bool> o_rst_sync{"o_rst_sync"};

  SC_HAS_PROCESS(AresetSyncCycle);
  explicit AresetSyncCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    // RST_POL=0 => negedge reset == negedge i_rst_async.
    sensitive << clk.pos() << i_rst_async.neg();
  }

 private:
  bool reset_level() const {
    return i_rst_async.read() ^ (P::kRstPol != 0);
  }

  void reset_regs() { sync_ff_.fill(P::kRstPol != 0); }

  void update_regs() {
    const std::array<bool, P::kStages> prev = sync_ff_;
    sync_ff_[0] = P::kRstPol == 0;
    for (int i = 1; i < P::kStages; ++i) {
      sync_ff_[static_cast<std::size_t>(i)] = prev[static_cast<std::size_t>(i - 1)];
    }
  }

  void drive_outputs() {
    o_rst_sync.write(sync_ff_[static_cast<std::size_t>(P::kStages - 1)]);
  }

  void eval() {
    if (!reset_level()) {
      reset_regs();
      drive_outputs();
      return;
    }
    update_regs();
    drive_outputs();
  }

  std::array<bool, P::kStages> sync_ff_{};
};

}  // namespace areset_sync
}  // namespace cbb_sc
