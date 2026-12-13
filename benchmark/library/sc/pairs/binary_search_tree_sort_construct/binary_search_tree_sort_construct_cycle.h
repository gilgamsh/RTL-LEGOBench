// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `binary_search_tree_sort_construct`.
//
// RTL:      benchmark/library/rtl/binary_search_tree_sort_construct.sv
// Contract: benchmark/library/contracts/binary_search_tree_algorithms_0014.json
//
// Cycle-accurate companion. One `eval` per posedge (plus the asynchronous
// reset edge):
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only (the nested
//             build/sort FSMs and the whole tree/stack/output arrays)
//   Tn.post : sorted_out/done are driven from the post-edge registers
//
// The RTL's IDLE state clears the tree, the stack and both outputs on every
// cycle, so sorted_out is valid only on the single done cycle.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "binary_search_tree_sort_construct_params.h"

namespace cbb_sc {
namespace binary_search_tree_sort_construct {

template <typename P = Params>
class BstSortConstructCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> reset{"reset"};
  sc_core::sc_in<std::uint64_t> data_in{"data_in"};
  sc_core::sc_in<bool> start{"start"};
  sc_core::sc_out<std::uint64_t> sorted_out{"sorted_out"};
  sc_core::sc_out<bool> done{"done"};

  SC_HAS_PROCESS(BstSortConstructCycle);
  explicit BstSortConstructCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << reset.pos();
  }

 private:
  void reset_all() {
    top_ = P::kTopIdle;
    build_ = P::kBuildInit;
    sort_ = P::kSortInit;
    root_ = P::kInvalidPtr;
    next_free_node_ = 0;
    sp_ = 0;
    input_index_ = 0;
    output_index_ = 0;
    current_node_ = 0;
    temp_data_ = 0;
    data_in_copy_ = 0;
    done_ = false;
    for (int i = 0; i < P::kArraySize; ++i) {
      keys_[i] = 0;
      left_[i] = P::kInvalidPtr;
      right_[i] = P::kInvalidPtr;
      stack_[i] = P::kInvalidPtr;
      temp_out_[i] = 0;
      sorted_out_[i] = 0;
    }
  }

  void clear_idle_state() {
    input_index_ = 0;
    output_index_ = 0;
    root_ = P::kInvalidPtr;
    next_free_node_ = 0;
    sp_ = 0;
    for (int i = 0; i < P::kArraySize; ++i) {
      keys_[i] = 0;
      left_[i] = P::kInvalidPtr;
      right_[i] = P::kInvalidPtr;
      stack_[i] = P::kInvalidPtr;
      temp_out_[i] = 0;
      sorted_out_[i] = 0;
    }
  }

  void update_regs() {
    switch (top_) {
      case P::kTopIdle:
        done_ = false;
        clear_idle_state();
        if (start.read()) {
          top_ = P::kTopBuild;
          build_ = P::kBuildInit;
          data_in_copy_ = data_in.read() & mask_of(P::kKeysBits);
        }
        break;

      case P::kTopBuild:
        switch (build_) {
          case P::kBuildInit:
            if (input_index_ < static_cast<std::uint64_t>(P::kArraySize)) {
              temp_data_ = P::key(data_in_copy_, static_cast<int>(input_index_));
              input_index_ += 1;
              build_ = P::kBuildInsert;
            } else {
              build_ = P::kBuildComplete;
            }
            break;
          case P::kBuildInsert:
            if (root_ == P::kInvalidPtr) {
              root_ = next_free_node_;
              keys_[next_free_node_] = temp_data_;
              next_free_node_ += 1;
              build_ = P::kBuildInit;
            } else {
              current_node_ = root_;
              build_ = P::kBuildTraverse;
            }
            break;
          case P::kBuildTraverse: {
            const int node = static_cast<int>(current_node_);
            if (temp_data_ < keys_[node]) {
              if (left_[node] == P::kInvalidPtr) {
                left_[node] = next_free_node_;
                keys_[next_free_node_] = temp_data_;
                next_free_node_ += 1;
                build_ = P::kBuildInit;
              } else {
                current_node_ = left_[node];
              }
            } else {
              if (right_[node] == P::kInvalidPtr) {
                right_[node] = next_free_node_;
                keys_[next_free_node_] = temp_data_;
                next_free_node_ += 1;
                build_ = P::kBuildInit;
              } else {
                current_node_ = right_[node];
              }
            }
            break;
          }
          case P::kBuildComplete:
            top_ = P::kTopSort;
            sort_ = P::kSortInit;
            break;
          default:
            break;
        }
        break;

      case P::kTopSort:
        switch (sort_) {
          case P::kSortInit:
            if (root_ != P::kInvalidPtr) {
              current_node_ = root_;
              sp_ = 0;
              sort_ = P::kSortLeft;
            }
            break;
          case P::kSortLeft: {
            const int node = static_cast<int>(current_node_);
            if (current_node_ != P::kInvalidPtr) {
              stack_[sp_] = current_node_;
              sp_ += 1;
              current_node_ = left_[node];
            } else {
              sort_ = P::kSortProcess;
            }
            break;
          }
          case P::kSortProcess:
            if (sp_ > 0) {
              const std::uint64_t prev_sp = sp_;
              sp_ = sp_ - 1;
              const std::uint64_t popped = stack_[prev_sp - 1];
              current_node_ = popped;
              // output_index is read pre-edge for the store and post-edge for
              // the increment, matching the RTL's non-blocking order.
              temp_out_[output_index_] = keys_[popped];
              output_index_ += 1;
              sort_ = P::kSortRight;
            } else {
              done_ = true;
              sort_ = P::kSortInit;
              top_ = P::kTopIdle;
              for (int i = 0; i < P::kArraySize; ++i) sorted_out_[i] = temp_out_[i];
            }
            break;
          case P::kSortRight:
            current_node_ = right_[static_cast<int>(current_node_)];
            sort_ = P::kSortLeft;
            break;
          default:
            break;
        }
        break;

      default:
        top_ = P::kTopIdle;
        break;
    }
  }

  void drive_outputs() {
    std::uint64_t packed = 0;
    for (int i = 0; i < P::kArraySize; ++i) {
      packed = P::with_key(packed, i, sorted_out_[i]);
    }
    sorted_out.write(packed);
    done.write(done_);
  }

  void eval() {
    if (reset.read()) {
      reset_all();
      drive_outputs();
      return;
    }
    update_regs();
    drive_outputs();
  }

  std::uint64_t top_ = P::kTopIdle;
  std::uint64_t build_ = P::kBuildInit;
  std::uint64_t sort_ = P::kSortInit;
  std::uint64_t data_in_copy_ = 0;
  std::uint64_t temp_data_ = 0;
  std::uint64_t keys_[P::kArraySize] = {0, 0, 0, 0, 0};
  std::uint64_t left_[P::kArraySize] = {P::kInvalidPtr, P::kInvalidPtr,
                                        P::kInvalidPtr, P::kInvalidPtr,
                                        P::kInvalidPtr};
  std::uint64_t right_[P::kArraySize] = {P::kInvalidPtr, P::kInvalidPtr,
                                         P::kInvalidPtr, P::kInvalidPtr,
                                         P::kInvalidPtr};
  std::uint64_t stack_[P::kArraySize] = {P::kInvalidPtr, P::kInvalidPtr,
                                         P::kInvalidPtr, P::kInvalidPtr,
                                         P::kInvalidPtr};
  std::uint64_t temp_out_[P::kArraySize] = {0, 0, 0, 0, 0};
  std::uint64_t sorted_out_[P::kArraySize] = {0, 0, 0, 0, 0};
  std::uint64_t root_ = P::kInvalidPtr;
  std::uint64_t next_free_node_ = 0;
  std::uint64_t sp_ = 0;
  std::uint64_t current_node_ = 0;
  std::uint64_t input_index_ = 0;
  std::uint64_t output_index_ = 0;
  bool done_ = false;
};

}  // namespace binary_search_tree_sort_construct
}  // namespace cbb_sc
