// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `bst_tree_construct`.
//
// RTL:      benchmark/library/rtl/bst_tree_construct.sv
// Contract: benchmark/library/contracts/binary_search_tree_algorithms_0014.json
//
// Cycle-accurate companion. One `eval` per posedge (plus the asynchronous
// reset edge):
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only
//   Tn.post : the tree outputs are driven from the post-edge registers
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "bst_tree_construct_params.h"

namespace cbb_sc {
namespace bst_tree_construct {

template <typename P = Params>
class BstTreeConstructCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> reset{"reset"};
  sc_core::sc_in<bool> start{"start"};
  sc_core::sc_in<std::uint64_t> data_in{"data_in"};
  sc_core::sc_out<std::uint64_t> keys{"keys"};
  sc_core::sc_out<std::uint64_t> left_child{"left_child"};
  sc_core::sc_out<std::uint64_t> right_child{"right_child"};
  sc_core::sc_out<std::uint64_t> root{"root"};
  sc_core::sc_out<bool> done{"done"};
  sc_core::sc_out<bool> invalid{"invalid"};

  SC_HAS_PROCESS(BstTreeConstructCycle);
  explicit BstTreeConstructCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << reset.pos();
  }

 private:
  void reset_all() {
    state_ = P::kIdle;
    data_copy_ = 0;
    pending_key_ = 0;
    input_index_ = 0;
    next_free_node_ = 0;
    current_node_ = 0;
    root_ = P::kInvalidPtr;
    done_ = false;
    invalid_ = false;
    keys_ = P::all_invalid_keys();
    left_ = P::all_invalid_children();
    right_ = P::all_invalid_children();
  }

  void update_regs() {
    switch (state_) {
      case P::kIdle:
        done_ = false;
        invalid_ = false;
        if (start.read()) {
          data_copy_ = data_in.read() & mask_of(P::kKeysBits);
          input_index_ = 0;
          next_free_node_ = 0;
          root_ = P::kInvalidPtr;
          keys_ = P::all_invalid_keys();
          left_ = P::all_invalid_children();
          right_ = P::all_invalid_children();
          state_ = P::invalid_input(data_in.read()) ? P::kInvalid : P::kLoad;
        }
        break;
      case P::kLoad:
        if (input_index_ < static_cast<std::uint64_t>(P::kArraySize)) {
          pending_key_ = P::key(data_copy_, static_cast<int>(input_index_));
          input_index_ += 1;
          state_ = P::kInsert;
        } else {
          state_ = P::kComplete;
        }
        break;
      case P::kInsert:
        if (root_ == P::kInvalidPtr) {
          root_ = 0;
          keys_ = P::with_key(keys_, 0, pending_key_);
          next_free_node_ = 1;
          state_ = P::kLoad;
        } else {
          current_node_ = root_;
          state_ = P::kTraverse;
        }
        break;
      case P::kTraverse: {
        const int node = static_cast<int>(current_node_);
        if (pending_key_ < P::key(keys_, node)) {
          if (P::child(left_, node) == P::kInvalidPtr) {
            left_ = P::with_child(left_, node, next_free_node_);
            keys_ = P::with_key(keys_, static_cast<int>(next_free_node_), pending_key_);
            next_free_node_ += 1;
            state_ = P::kLoad;
          } else {
            current_node_ = P::child(left_, node);
          }
        } else {
          if (P::child(right_, node) == P::kInvalidPtr) {
            right_ = P::with_child(right_, node, next_free_node_);
            keys_ = P::with_key(keys_, static_cast<int>(next_free_node_), pending_key_);
            next_free_node_ += 1;
            state_ = P::kLoad;
          } else {
            current_node_ = P::child(right_, node);
          }
        }
        break;
      }
      case P::kComplete:
        done_ = true;
        invalid_ = false;
        state_ = P::kIdle;
        break;
      case P::kInvalid:
        keys_ = P::all_invalid_keys();
        left_ = P::all_invalid_children();
        right_ = P::all_invalid_children();
        root_ = P::kInvalidPtr;
        done_ = true;
        invalid_ = true;
        state_ = P::kIdle;
        break;
      default:
        state_ = P::kIdle;
        break;
    }
  }

  void drive_outputs() {
    keys.write(keys_);
    left_child.write(left_);
    right_child.write(right_);
    root.write(root_);
    done.write(done_);
    invalid.write(invalid_);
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

  std::uint64_t state_ = P::kIdle;
  std::uint64_t data_copy_ = 0;
  std::uint64_t pending_key_ = 0;
  std::uint64_t input_index_ = 0;
  std::uint64_t next_free_node_ = 0;
  std::uint64_t current_node_ = 0;
  std::uint64_t root_ = P::kInvalidPtr;
  std::uint64_t keys_ = 0;
  std::uint64_t left_ = 0;
  std::uint64_t right_ = 0;
  bool done_ = false;
  bool invalid_ = false;
};

}  // namespace bst_tree_construct
}  // namespace cbb_sc
