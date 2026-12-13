// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `selection_sort` (RTL module
// selection_sorting_engine).
//
// RTL:      benchmark/library/rtl/selection_sort.sv
// Contract: benchmark/library/contracts/sorter_0026.json
//
// Cycle-accurate companion. One `eval` per posedge (plus the asynchronous
// reset edge):
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only
//   Tn.post : done/out_data are driven from the post-edge registers
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "selection_sort_params.h"

namespace cbb_sc {
namespace selection_sort {

template <typename P = Params>
class SelectionSortCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<bool> start{"start"};
  sc_core::sc_in<std::uint64_t> in_data{"in_data"};
  sc_core::sc_out<bool> done{"done"};
  sc_core::sc_out<std::uint64_t> out_data{"out_data"};

  SC_HAS_PROCESS(SelectionSortCycle);
  explicit SelectionSortCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst.pos();
  }

 private:
  void reset() {
    state_ = P::kIdle;
    i_ = 0;
    j_ = 0;
    min_idx_ = 0;
    min_val_ = 0;
    done_ = false;
    out_data_ = 0;
    for (int k = 0; k < P::kN; ++k) array_[k] = 0;
  }

  void compute_comb() {
    switch (state_) {
      case P::kIdle: next_state_ = start.read() ? P::kLoad : P::kIdle; break;
      case P::kLoad: next_state_ = P::kFind; break;
      case P::kFind: next_state_ = P::kCheck; break;
      case P::kCheck:
        next_state_ = (j_ == P::kN - 1) ? P::kSwap : P::kCheck;
        break;
      case P::kSwap: next_state_ = P::kNext; break;
      case P::kNext:
        next_state_ = (i_ == P::kN - 2) ? P::kDone : P::kFind;
        break;
      case P::kDone: next_state_ = P::kIdle; break;
      default: next_state_ = P::kIdle; break;
    }
  }

  void update_regs() {
    const std::uint64_t prev = state_;
    // always block A: done/out_data.
    done_ = (prev == P::kDone);
    if (prev == P::kDone) {
      std::uint64_t values[P::kN];
      for (int k = 0; k < P::kN; ++k) values[k] = array_[k];
      out_data_ = P::pack(values);
    }
    // always block B: array and selection counters.
    switch (prev) {
      case P::kLoad:
        for (int k = 0; k < P::kN; ++k) array_[k] = P::element(in_data.read(), k);
        i_ = 0;
        j_ = 0;
        min_idx_ = 0;
        min_val_ = 0;
        break;
      case P::kFind:
        j_ = (i_ + 1) & P::kIndexMask;
        min_idx_ = i_;
        min_val_ = array_[i_];
        break;
      case P::kCheck:
        if (array_[j_] < min_val_) {
          min_val_ = array_[j_];
          min_idx_ = j_;
        }
        if (j_ < P::kN - 1) j_ = (j_ + 1) & P::kIndexMask;
        break;
      case P::kSwap:
        if (min_idx_ != i_) {
          const std::uint64_t tmp = array_[i_];
          array_[i_] = array_[min_idx_];
          array_[min_idx_] = tmp;
        }
        break;
      case P::kNext:
        i_ = (i_ + 1) & P::kIndexMask;
        break;
      default:
        break;
    }
    state_ = next_state_;
  }

  void drive_outputs() {
    done.write(done_);
    out_data.write(out_data_);
  }

  void eval() {
    if (rst.read()) {
      reset();
      drive_outputs();
      return;
    }
    compute_comb();
    update_regs();
    drive_outputs();
  }

  std::uint64_t state_ = P::kIdle;
  std::uint64_t i_ = 0;
  std::uint64_t j_ = 0;
  std::uint64_t min_idx_ = 0;
  std::uint64_t min_val_ = 0;
  std::uint64_t array_[P::kN] = {0, 0, 0, 0, 0, 0, 0, 0};
  std::uint64_t out_data_ = 0;
  bool done_ = false;

  std::uint64_t next_state_ = P::kIdle;
};

}  // namespace selection_sort
}  // namespace cbb_sc
