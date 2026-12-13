// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `brick_sort` (RTL module
// brick_sorting_engine).
//
// RTL:      benchmark/library/rtl/brick_sort.sv
// Contract: benchmark/library/contracts/sorter_0026.json
//
// Cycle-accurate companion. One `eval` per posedge (plus the asynchronous
// reset edge):
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only; a pass
//             compare-swaps all pairs in parallel from the pre-edge array
//   Tn.post : done/out_data are driven from the post-edge registers
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "brick_sort_params.h"

namespace cbb_sc {
namespace brick_sort {

template <typename P = Params>
class BrickSortCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<bool> start{"start"};
  sc_core::sc_in<std::uint64_t> in_data{"in_data"};
  sc_core::sc_out<bool> done{"done"};
  sc_core::sc_out<std::uint64_t> out_data{"out_data"};

  SC_HAS_PROCESS(BrickSortCycle);
  explicit BrickSortCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst.pos();
  }

 private:
  void reset() {
    state_ = P::kIdle;
    pass_cnt_ = 0;
    done_ = false;
    out_data_ = 0;
    for (int k = 0; k < P::kN; ++k) array_[k] = 0;
  }

  void compute_comb() {
    switch (state_) {
      case P::kIdle: next_state_ = start.read() ? P::kLoad : P::kIdle; break;
      case P::kLoad: next_state_ = P::kSort; break;
      case P::kSort: next_state_ = (pass_cnt_ == P::kN) ? P::kDone : P::kSort; break;
      case P::kDone: next_state_ = start.read() ? P::kDone : P::kIdle; break;
      default: next_state_ = P::kIdle; break;
    }
  }

  // One odd/even transposition pass over the pre-edge array.
  void transposition_pass(bool odd_phase) {
    std::uint64_t next[P::kN];
    for (int i = 0; i < P::kN; ++i) next[i] = array_[i];
    const int first = odd_phase ? 1 : 0;
    for (int p = first; p + 1 < P::kN; p += 2) {
      if (array_[p] > array_[p + 1]) {
        next[p] = array_[p + 1];
        next[p + 1] = array_[p];
      }
    }
    for (int i = 0; i < P::kN; ++i) array_[i] = next[i];
  }

  void update_regs() {
    const std::uint64_t prev = state_;
    switch (prev) {
      case P::kIdle:
        done_ = false;
        pass_cnt_ = 0;
        break;
      case P::kLoad:
        for (int k = 0; k < P::kN; ++k) array_[k] = P::element(in_data.read(), k);
        pass_cnt_ = 0;
        break;
      case P::kSort:
        transposition_pass((pass_cnt_ & 1u) != 0);
        pass_cnt_ = (pass_cnt_ + 1) & P::kPassMask;
        break;
      case P::kDone:
        done_ = true;
        {
          std::uint64_t values[P::kN];
          for (int k = 0; k < P::kN; ++k) values[k] = array_[k];
          out_data_ = P::pack(values);
        }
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
  std::uint64_t pass_cnt_ = 0;
  std::uint64_t array_[P::kN] = {0, 0, 0, 0, 0, 0, 0, 0};
  std::uint64_t out_data_ = 0;
  bool done_ = false;

  std::uint64_t next_state_ = P::kIdle;
};

}  // namespace brick_sort
}  // namespace cbb_sc
