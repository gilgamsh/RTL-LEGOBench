// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `modulator`.
//
// RTL:      benchmark/library/rtl/modulator.sv
// Contract: benchmark/library/contracts/low_power_channel_0001.json
//
// Cycle-accurate companion with a SYNCHRONOUS ACTIVE-HIGH reset: there is no
// reset edge in the sensitivity list, the reset is applied inside the posedge
// eval, exactly like the RTL's `always_ff @(posedge clk)`.
//
//   Tn.pre  : rst/enable sampled
//   Tn.edge : the counter clears or increments from its pre-edge value
//   Tn.post : mod_signal drives the post-edge counter (a continuous assign)
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "modulator_params.h"

namespace cbb_sc {
namespace modulator {

template <typename P = Params>
class ModulatorCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<bool> enable{"enable"};
  sc_core::sc_out<std::uint64_t> mod_signal{"mod_signal"};

  SC_HAS_PROCESS(ModulatorCycle);
  explicit ModulatorCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

 private:
  void eval() {
    if (rst.read()) {
      counter_ = 0;
    } else if (enable.read()) {
      counter_ = (counter_ + 1) & P::kMask;
    }
    mod_signal.write(counter_);
  }

  std::uint64_t counter_ = 0;
};

}  // namespace modulator
}  // namespace cbb_sc
