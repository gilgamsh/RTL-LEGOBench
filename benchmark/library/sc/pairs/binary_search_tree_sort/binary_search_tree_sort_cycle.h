// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `binary_search_tree_sort`.
//
// RTL:      benchmark/library/rtl/binary_search_tree_sort.sv
// Contract: benchmark/library/contracts/binary_search_tree_algorithms_0014.json
//
// Cycle-accurate companion. One `eval` per posedge (plus the asynchronous
// reset edge):
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only (sp and
//             output_index are integers in the RTL and are not truncated)
//   Tn.post : sorted_out/done/invalid are driven from the post-edge registers
//
// done and invalid are one-cycle pulses; sorted_out holds after done because
// the RTL's IDLE state does not clear it.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "binary_search_tree_sort_params.h"

namespace cbb_sc {
namespace binary_search_tree_sort {

template <typename P = Params>
class BstSortTreeCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> reset{"reset"};
  sc_core::sc_in<bool> start{"start"};
  sc_core::sc_in<std::uint64_t> root{"root"};
  sc_core::sc_in<std::uint64_t> keys{"keys"};
  sc_core::sc_in<std::uint64_t> left_child{"left_child"};
  sc_core::sc_in<std::uint64_t> right_child{"right_child"};
  sc_core::sc_out<std::uint64_t> sorted_out{"sorted_out"};
  sc_core::sc_out<bool> done{"done"};
  sc_core::sc_out<bool> invalid{"invalid"};

  SC_HAS_PROCESS(BstSortTreeCycle);
  explicit BstSortTreeCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << reset.pos();
  }

 private:
  void reset_all() {
    state_ = P::kIdle;
    stack_ = P::all_invalid_children();
    sp_ = 0;
    output_index_ = 0;
    current_node_ = P::kInvalidPtr;
    sorted_out_ = P::all_invalid_keys();
    done_ = false;
    invalid_ = false;
  }

  // Safe left/right read: the RTL indexes with current_node only after the
  // `current_node < ARRAY_SIZE` guard.
  std::uint64_t child_at(std::uint64_t children, std::uint64_t node) {
    if (node >= static_cast<std::uint64_t>(P::kArraySize)) return P::kInvalidPtr;
    return P::child(children, static_cast<int>(node));
  }

  void update_regs() {
    const std::uint64_t root_in = root.read() & P::kPtrMask;
    const std::uint64_t keys_in = keys.read();
    switch (state_) {
      case P::kIdle:
        done_ = false;
        invalid_ = false;
        if (start.read()) {
          stack_ = P::all_invalid_children();
          sp_ = 0;
          output_index_ = 0;
          sorted_out_ = P::all_invalid_keys();
          state_ = P::kInit;
        }
        break;
      case P::kInit:
        if (root_in == P::kInvalidPtr) {
          invalid_ = true;
          state_ = P::kIdle;
        } else {
          current_node_ = root_in;
          state_ = P::kLeft;
        }
        break;
      case P::kLeft:
        if (current_node_ != P::kInvalidPtr) {
          if (current_node_ < static_cast<std::uint64_t>(P::kArraySize) &&
              sp_ < static_cast<std::uint64_t>(P::kArraySize)) {
            stack_ = P::with_child(stack_, static_cast<int>(sp_), current_node_);
            sp_ += 1;
            current_node_ = child_at(left_child.read(), current_node_);
          } else {
            invalid_ = true;
            state_ = P::kIdle;
          }
        } else {
          state_ = P::kProcess;
        }
        break;
      case P::kProcess:
        if (sp_ > 0) {
          const std::uint64_t prev_sp = sp_;
          sp_ = sp_ - 1;
          const std::uint64_t popped =
              P::child(stack_, static_cast<int>(prev_sp - 1));
          current_node_ = popped;
          sorted_out_ = P::with_key(sorted_out_, static_cast<int>(output_index_),
                                    P::key(keys_in, static_cast<int>(popped)));
          output_index_ += 1;
          state_ = P::kRight;
        } else {
          done_ = true;
          state_ = P::kIdle;
        }
        break;
      case P::kRight:
        current_node_ = child_at(right_child.read(), current_node_);
        state_ = P::kLeft;
        break;
      default:
        state_ = P::kIdle;
        break;
    }
  }

  void drive_outputs() {
    sorted_out.write(sorted_out_);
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
  std::uint64_t stack_ = 0;
  std::uint64_t sp_ = 0;
  std::uint64_t output_index_ = 0;
  std::uint64_t current_node_ = P::kInvalidPtr;
  std::uint64_t sorted_out_ = 0;
  bool done_ = false;
  bool invalid_ = false;
};

}  // namespace binary_search_tree_sort
}  // namespace cbb_sc
