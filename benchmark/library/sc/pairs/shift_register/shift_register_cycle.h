// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `shift_register`.
//
// RTL:      benchmark/library/rtl/shift_register.sv
// Contract: none.
//
// Cycle-accurate companion with an ASYNCHRONOUS ACTIVE-LOW reset:
//
//   Tn.pre  : load/new_sample sampled
//   Tn.edge : reg_array[0] takes the new sample and every other tap shifts
//             from its PRE-edge neighbour; data_out_val registers `load`
//   Tn.post : data_out is a continuous assign of reg_array, so the taps are
//             visible in the same cycle as the shift
#pragma once

#include <systemc>

#include <array>
#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "shift_register_params.h"

namespace cbb_sc {
namespace shift_register {

template <typename P = Params>
class ShiftRegisterCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> arst_n{"arst_n"};
  sc_core::sc_in<bool> load{"load"};
  sc_core::sc_in<std::uint64_t> new_sample{"new_sample"};
  sc_core::sc_out<std::uint64_t> data_out_packed{"data_out_packed"};
  sc_core::sc_out<bool> data_out_val{"data_out_val"};

  SC_HAS_PROCESS(ShiftRegisterCycle);
  explicit ShiftRegisterCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << arst_n.neg();
  }

 private:
  void reset_regs() {
    reg_array_.fill(0);
    data_out_val_ = false;
  }

  void compute_comb() {
    load_ = load.read();
    sample_ = new_sample.read() & P::kDataMask;
  }

  void update_regs() {
    const std::array<std::uint64_t, P::kTaps> prev = reg_array_;
    if (load_) {
      reg_array_[0] = sample_;
      for (int i = P::kTaps - 1; i > 0; --i) {
        reg_array_[static_cast<std::size_t>(i)] = prev[static_cast<std::size_t>(i - 1)];
      }
      data_out_val_ = true;
    } else {
      data_out_val_ = false;
    }
  }

  void drive_outputs() {
    data_out_packed.write(pack_taps<P>(reg_array_));
    data_out_val.write(data_out_val_);
  }

  void eval() {
    if (!arst_n.read()) {
      reset_regs();
      drive_outputs();
      return;
    }
    compute_comb();
    update_regs();
    drive_outputs();
  }

  bool load_ = false;
  std::uint64_t sample_ = 0;
  bool data_out_val_ = false;
  std::array<std::uint64_t, P::kTaps> reg_array_{};
};

}  // namespace shift_register
}  // namespace cbb_sc
