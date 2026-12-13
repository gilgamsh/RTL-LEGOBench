// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `bubble_sort` (RTL module
// bubble_sorting_engine).
//
// RTL:      benchmark/library/rtl/bubble_sort.sv
// Contract: benchmark/library/contracts/sorter_0026.json
//
// Cycle-accurate companion. One `eval` per posedge (plus the asynchronous
// reset edge):
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only (the
//             compare-swap reads val_j/val_j1, which are pre-edge wires)
//   Tn.post : done/out_data are driven from the post-edge registers
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "bubble_sort_params.h"

namespace cbb_sc {
namespace bubble_sort {

template <typename P = Params>
class BubbleSortCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<bool> start{"start"};
  sc_core::sc_in<std::uint64_t> in_data{"in_data"};
  sc_core::sc_out<bool> done{"done"};
  sc_core::sc_out<std::uint64_t> out_data{"out_data"};

  SC_HAS_PROCESS(BubbleSortCycle);
  explicit BubbleSortCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst.pos();
  }

 private:
  void reset() {
    state_ = P::kIdle;
    i_ = 0;
    j_ = 0;
    done_ = false;
    out_data_ = 0;
    for (int k = 0; k < P::kN; ++k) array_[k] = 0;
  }

  // always @(*): next_state and the compare-swap wires, from pre-edge values.
  void compute_comb() {
    next_state_ = state_;
    if (state_ == P::kIdle) {
      if (start.read()) next_state_ = P::kSorting;
    } else if (state_ == P::kSorting) {
      if (i_ == P::kN - 1 && j_ == P::kN - 2) next_state_ = P::kDone;
    } else if (state_ == P::kDone) {
      next_state_ = P::kIdle;
    } else {
      next_state_ = P::kIdle;
    }
    val_j_ = array_[j_];
    val_j1_ = array_[(j_ + 1) % P::kN];
  }

  void update_regs() {
    const std::uint64_t prev_state = state_;
    if (prev_state == P::kIdle) {
      done_ = false;
      if (start.read()) {
        for (int k = 0; k < P::kN; ++k) {
          array_[k] = P::element(in_data.read(), k);
        }
        i_ = 0;
        j_ = 0;
      }
    } else if (prev_state == P::kSorting) {
      if (val_j_ > val_j1_) {
        array_[j_] = val_j1_;
        array_[(j_ + 1) % P::kN] = val_j_;
      }
      if (j_ == P::kN - 2) {
        j_ = 0;
        i_ = (i_ + 1) & P::kIndexMask;
      } else {
        j_ = j_ + 1;
      }
    } else if (prev_state == P::kDone) {
      done_ = true;
      std::uint64_t values[P::kN];
      for (int k = 0; k < P::kN; ++k) values[k] = array_[k];
      out_data_ = P::pack(values);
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
  std::uint64_t array_[P::kN] = {0, 0, 0, 0, 0, 0, 0, 0};
  std::uint64_t out_data_ = 0;
  bool done_ = false;

  std::uint64_t next_state_ = P::kIdle;
  std::uint64_t val_j_ = 0;
  std::uint64_t val_j1_ = 0;
};

}  // namespace bubble_sort
}  // namespace cbb_sc
