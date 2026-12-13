// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `merge_sort` (RTL module
// merge_sorting_engine).
//
// RTL:      benchmark/library/rtl/merge_sort.sv
// Contract: benchmark/library/contracts/sorter_0026.json
//
// Cycle-accurate companion. One `eval` per posedge (plus the asynchronous
// reset edge):
//
//   Tn.pre  : inputs and register values sampled at the posedge; the merge
//             wires (left_end/right_end/l_addr/r_addr/left_val/right_val) are
//             the RTL's always @(*) block, evaluated from pre-edge values
//   Tn.edge : every register is written from pre-edge values only
//   Tn.post : done/out_data are driven from the post-edge registers
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "merge_sort_params.h"

namespace cbb_sc {
namespace merge_sort {

template <typename P = Params>
class MergeSortCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<bool> start{"start"};
  sc_core::sc_in<std::uint64_t> in_data{"in_data"};
  sc_core::sc_out<bool> done{"done"};
  sc_core::sc_out<std::uint64_t> out_data{"out_data"};

  SC_HAS_PROCESS(MergeSortCycle);
  explicit MergeSortCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst.pos();
  }

 private:
  void reset() {
    state_ = P::kIdle;
    base_idx_ = 0;
    left_idx_ = 0;
    right_idx_ = 0;
    merge_idx_ = 0;
    subarray_size_ = 1;
    done_ = false;
    out_data_ = 0;
    for (int k = 0; k < P::kN; ++k) {
      data_mem_[k] = 0;
      tmp_merge_[k] = 0;
    }
  }

  // always @(*): the merge address/value wires, from pre-edge values.
  void compute_comb() {
    if (state_ != P::kMerge) {
      left_end_ = 0;
      right_end_ = 0;
      l_addr_ = 0;
      r_addr_ = 0;
      left_val_ = 0;
      right_val_ = 0;
      return;
    }
    left_end_ = (base_idx_ + subarray_size_ - 1) & P::kAddrMask;
    right_end_ = (base_idx_ + ((subarray_size_ << 1) & P::kAddrMask) - 1) &
                 P::kAddrMask;
    if (left_end_ >= P::kN) left_end_ = P::kN - 1;
    if (right_end_ >= P::kN) right_end_ = P::kN - 1;
    l_addr_ = (base_idx_ + left_idx_) & P::kAddrMask;
    r_addr_ = (base_idx_ + subarray_size_ + right_idx_) & P::kAddrMask;
    left_val_ = ((l_addr_ <= left_end_) && (l_addr_ < P::kN))
                    ? data_mem_[l_addr_]
                    : P::kElemMask;
    right_val_ = ((r_addr_ <= right_end_) && (r_addr_ < P::kN))
                     ? data_mem_[r_addr_]
                     : P::kElemMask;
  }

  void update_regs() {
    const std::uint64_t prev = state_;
    switch (prev) {
      case P::kIdle:
        done_ = false;
        if (start.read()) state_ = P::kLoad;
        break;
      case P::kLoad:
        for (int i = 0; i < P::kN; ++i) data_mem_[i] = P::element(in_data.read(), i);
        base_idx_ = 0;
        left_idx_ = 0;
        right_idx_ = 0;
        merge_idx_ = 0;
        subarray_size_ = 1;
        state_ = P::kSort;
        break;
      case P::kSort:
        if (subarray_size_ >= P::kN) {
          state_ = P::kDone;
        } else {
          base_idx_ = 0;
          merge_idx_ = 0;
          left_idx_ = 0;
          right_idx_ = 0;
          state_ = P::kMerge;
        }
        break;
      case P::kMerge:
        if (l_addr_ <= left_end_ && r_addr_ <= right_end_) {
          if (left_val_ <= right_val_) {
            tmp_merge_[merge_idx_] = left_val_;
            left_idx_ = (left_idx_ + 1) & P::kAddrMask;
          } else {
            tmp_merge_[merge_idx_] = right_val_;
            right_idx_ = (right_idx_ + 1) & P::kAddrMask;
          }
          merge_idx_ = (merge_idx_ + 1) & P::kAddrMask;
        } else if (l_addr_ <= left_end_) {
          tmp_merge_[merge_idx_] = left_val_;
          left_idx_ = (left_idx_ + 1) & P::kAddrMask;
          merge_idx_ = (merge_idx_ + 1) & P::kAddrMask;
        } else if (r_addr_ <= right_end_) {
          tmp_merge_[merge_idx_] = right_val_;
          right_idx_ = (right_idx_ + 1) & P::kAddrMask;
          merge_idx_ = (merge_idx_ + 1) & P::kAddrMask;
        } else {
          const std::uint64_t pre_base = base_idx_;
          for (int k = 0; k < P::kN; ++k) {
            if (k < static_cast<int>(merge_idx_) &&
                k < static_cast<int>((subarray_size_ << 1) & P::kAddrMask) &&
                (pre_base + static_cast<std::uint64_t>(k)) < P::kN) {
              data_mem_[pre_base + static_cast<std::uint64_t>(k)] = tmp_merge_[k];
            }
          }
          const std::uint64_t step_back = (subarray_size_ << 1) & P::kAddrMask;
          base_idx_ = (pre_base + step_back) & P::kAddrMask;
          left_idx_ = 0;
          right_idx_ = 0;
          merge_idx_ = 0;
          if ((pre_base + step_back) >= P::kN) {
            subarray_size_ = (subarray_size_ << 1) & P::kAddrMask;
            state_ = P::kSort;
          }
        }
        break;
      case P::kDone:
        {
          std::uint64_t values[P::kN];
          for (int i = 0; i < P::kN; ++i) values[i] = data_mem_[i];
          out_data_ = P::pack(values);
        }
        done_ = true;
        state_ = P::kIdle;
        break;
      default:
        state_ = P::kIdle;
        break;
    }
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
  std::uint64_t base_idx_ = 0;
  std::uint64_t left_idx_ = 0;
  std::uint64_t right_idx_ = 0;
  std::uint64_t merge_idx_ = 0;
  std::uint64_t subarray_size_ = 1;
  std::uint64_t data_mem_[P::kN] = {0, 0, 0, 0, 0, 0, 0, 0};
  std::uint64_t tmp_merge_[P::kN] = {0, 0, 0, 0, 0, 0, 0, 0};
  std::uint64_t out_data_ = 0;
  bool done_ = false;

  std::uint64_t left_end_ = 0;
  std::uint64_t right_end_ = 0;
  std::uint64_t l_addr_ = 0;
  std::uint64_t r_addr_ = 0;
  std::uint64_t left_val_ = 0;
  std::uint64_t right_val_ = 0;
};

}  // namespace merge_sort
}  // namespace cbb_sc
