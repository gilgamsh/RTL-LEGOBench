// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `sorting_engine`.
//
// RTL:      benchmark/library/rtl/sorting_engine.sv
// Contract: benchmark/library/contracts/sorter_0016.json
//
// Cycle-accurate companion. One `eval` per posedge (plus the asynchronous
// reset edge):
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only
//   Tn.post : done/out_data are driven from the post-edge registers
//
// The RTL reset clears only state/done/out_data/merge_count/ptr1/ptr2; the
// data arrays keep their contents, which is reproduced here.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "sorting_engine_params.h"

namespace cbb_sc {
namespace sorting_engine {

template <typename P = Params>
class SortingEngineCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst{"rst"};
  sc_core::sc_in<bool> start{"start"};
  sc_core::sc_in<std::uint64_t> in_data{"in_data"};
  sc_core::sc_out<bool> done{"done"};
  sc_core::sc_out<std::uint64_t> out_data{"out_data"};

  SC_HAS_PROCESS(SortingEngineCycle);
  explicit SortingEngineCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst.pos();
  }

 private:
  void reset() {
    state_ = P::kIdle;
    done_ = false;
    out_data_ = 0;
    merge_count_ = 0;
    ptr1_ = 0;
    ptr2_ = 0;
  }

  // One merge step over pre-edge pointers/arrays. Returns the value to store
  // (valid_ false when both sub-arrays are exhausted).
  std::uint64_t merge_step(std::uint64_t ptr1, std::uint64_t ptr2,
                           std::uint64_t len1, std::uint64_t len2,
                           const std::uint64_t* array1,
                           const std::uint64_t* array2, bool& take1,
                           bool& take2, bool& valid) {
    take1 = false;
    take2 = false;
    valid = false;
    if (ptr1 < len1 && ptr2 < len2) {
      valid = true;
      if (array1[ptr1] <= array2[ptr2]) {
        take1 = true;
        return array1[ptr1];
      }
      take2 = true;
      return array2[ptr2];
    }
    if (ptr1 < len1) {
      valid = true;
      take1 = true;
      return array1[ptr1];
    }
    if (ptr2 < len2) {
      valid = true;
      take2 = true;
      return array2[ptr2];
    }
    return 0;
  }

  void update_regs() {
    const std::uint64_t prev = state_;
    bool take1 = false, take2 = false, valid = false;
    switch (prev) {
      case P::kIdle:
        done_ = false;
        if (start.read()) state_ = P::kLoad;
        break;
      case P::kLoad:
        for (int i = 0; i < P::kN; ++i) stage0_[i] = P::element(in_data.read(), i);
        state_ = P::kSortPairs;
        break;
      case P::kSortPairs:
        for (int p = 0; p < P::kN; p += 2) {
          if (stage0_[p] <= stage0_[p + 1]) {
            sorted_pairs_[p] = stage0_[p];
            sorted_pairs_[p + 1] = stage0_[p + 1];
          } else {
            sorted_pairs_[p] = stage0_[p + 1];
            sorted_pairs_[p + 1] = stage0_[p];
          }
        }
        ptr1_ = 0;
        ptr2_ = 0;
        merge_count_ = 0;
        state_ = P::kMerge21;
        break;
      case P::kMerge21: {
        const std::uint64_t v = merge_step(ptr1_, ptr2_, 2, 2, &sorted_pairs_[0],
                                           &sorted_pairs_[2], take1, take2, valid);
        if (valid) merge4_right_[merge_count_] = v;
        if (take1) ptr1_ = (ptr1_ + 1) & P::kPtrMask;
        if (take2) ptr2_ = (ptr2_ + 1) & P::kPtrMask;
        if (merge_count_ == 3) {
          merge_count_ = 0;
          ptr1_ = 0;
          ptr2_ = 0;
          state_ = P::kMerge22;
        } else {
          merge_count_ = (merge_count_ + 1) & P::kCountMask;
        }
        break;
      }
      case P::kMerge22: {
        const std::uint64_t v = merge_step(ptr1_, ptr2_, 2, 2, &sorted_pairs_[4],
                                           &sorted_pairs_[6], take1, take2, valid);
        if (valid) merge4_left_[merge_count_] = v;
        if (take1) ptr1_ = (ptr1_ + 1) & P::kPtrMask;
        if (take2) ptr2_ = (ptr2_ + 1) & P::kPtrMask;
        if (merge_count_ == 3) {
          merge_count_ = 0;
          ptr1_ = 0;
          ptr2_ = 0;
          state_ = P::kMerge4;
        } else {
          merge_count_ = (merge_count_ + 1) & P::kCountMask;
        }
        break;
      }
      case P::kMerge4: {
        const std::uint64_t v = merge_step(ptr1_, ptr2_, 4, 4, merge4_right_,
                                           merge4_left_, take1, take2, valid);
        if (valid) final_sorted_[merge_count_] = v;
        if (take1) ptr1_ = (ptr1_ + 1) & P::kPtrMask;
        if (take2) ptr2_ = (ptr2_ + 1) & P::kPtrMask;
        if (merge_count_ == 7) {
          merge_count_ = 0;
          state_ = P::kDone;
        } else {
          merge_count_ = (merge_count_ + 1) & P::kCountMask;
        }
        break;
      }
      case P::kDone: {
        std::uint64_t values[P::kN];
        for (int i = 0; i < P::kN; ++i) values[i] = final_sorted_[i];
        out_data_ = P::pack(values);
        done_ = true;
        state_ = P::kIdle;
        break;
      }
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
    update_regs();
    drive_outputs();
  }

  std::uint64_t state_ = P::kIdle;
  std::uint64_t merge_count_ = 0;
  std::uint64_t ptr1_ = 0;
  std::uint64_t ptr2_ = 0;
  std::uint64_t stage0_[P::kN] = {0, 0, 0, 0, 0, 0, 0, 0};
  std::uint64_t sorted_pairs_[P::kN] = {0, 0, 0, 0, 0, 0, 0, 0};
  std::uint64_t merge4_right_[4] = {0, 0, 0, 0};
  std::uint64_t merge4_left_[4] = {0, 0, 0, 0};
  std::uint64_t final_sorted_[P::kN] = {0, 0, 0, 0, 0, 0, 0, 0};
  std::uint64_t out_data_ = 0;
  bool done_ = false;
};

}  // namespace sorting_engine
}  // namespace cbb_sc
