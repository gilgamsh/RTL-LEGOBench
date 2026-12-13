// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `search_binary_search_tree`.
//
// RTL:      benchmark/library/rtl/search_binary_search_tree.sv
// Contract: benchmark/library/contracts/binary_search_tree_algorithms_0014.json
//
// Cycle-accurate companion. One `eval` per posedge (plus the asynchronous
// reset edge):
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only
//   Tn.post : key_position/complete_found/search_invalid are driven from the
//             post-edge registers
//
// complete_found and search_invalid are cleared every cycle by the RTL, so
// they are one-cycle pulses.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "search_binary_search_tree_params.h"

namespace cbb_sc {
namespace search_binary_search_tree {

template <typename P = Params>
class SearchBinarySearchTreeCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> reset{"reset"};
  sc_core::sc_in<bool> start{"start"};
  sc_core::sc_in<std::uint64_t> search_key{"search_key"};
  sc_core::sc_in<std::uint64_t> root{"root"};
  sc_core::sc_in<std::uint64_t> keys{"keys"};
  sc_core::sc_in<std::uint64_t> left_child{"left_child"};
  sc_core::sc_in<std::uint64_t> right_child{"right_child"};
  sc_core::sc_out<std::uint64_t> key_position{"key_position"};
  sc_core::sc_out<bool> complete_found{"complete_found"};
  sc_core::sc_out<bool> search_invalid{"search_invalid"};

  SC_HAS_PROCESS(SearchBinarySearchTreeCycle);
  explicit SearchBinarySearchTreeCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << reset.pos();
  }

 private:
  void reset_all() {
    busy_ = false;
    current_ = P::kInvalidPtr;
    steps_ = 0;
    key_position_ = P::kInvalidPtr;
    complete_found_ = false;
    search_invalid_ = false;
  }

  static std::uint64_t key_at(std::uint64_t keys, std::uint64_t index) {
    if (index >= static_cast<std::uint64_t>(P::kArraySize)) return P::kInvalidKey;
    return P::key(keys, static_cast<int>(index));
  }

  void update_regs() {
    complete_found_ = false;
    search_invalid_ = false;
    const std::uint64_t root_in = root.read() & P::kPtrMask;
    const std::uint64_t keys_in = keys.read();
    if (!busy_) {
      if (start.read()) {
        key_position_ = P::kInvalidPtr;
        steps_ = 0;
        if (root_in == P::kInvalidPtr ||
            root_in >= static_cast<std::uint64_t>(P::kArraySize) ||
            key_at(keys_in, root_in) == P::kInvalidKey) {
          search_invalid_ = true;
        } else {
          current_ = root_in;
          busy_ = true;
        }
      }
    } else if (current_ == P::kInvalidPtr ||
               current_ >= static_cast<std::uint64_t>(P::kArraySize) ||
               steps_ >= static_cast<std::uint64_t>(P::kArraySize) ||
               key_at(keys_in, current_) == P::kInvalidKey) {
      busy_ = false;
      key_position_ = P::kInvalidPtr;
      search_invalid_ = true;
    } else if (key_at(keys_in, current_) == (search_key.read() & P::kKeyMask)) {
      key_position_ = P::inorder_rank(search_key.read() & P::kKeyMask, keys_in);
      complete_found_ = true;
      busy_ = false;
    } else {
      steps_ += 1;
      if ((search_key.read() & P::kKeyMask) < key_at(keys_in, current_)) {
        current_ = P::child(left_child.read(), static_cast<int>(current_));
      } else {
        current_ = P::child(right_child.read(), static_cast<int>(current_));
      }
    }
  }

  void drive_outputs() {
    key_position.write(key_position_);
    complete_found.write(complete_found_);
    search_invalid.write(search_invalid_);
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

  bool busy_ = false;
  std::uint64_t current_ = P::kInvalidPtr;
  std::uint64_t steps_ = 0;
  std::uint64_t key_position_ = P::kInvalidPtr;
  bool complete_found_ = false;
  bool search_invalid_ = false;
};

}  // namespace search_binary_search_tree
}  // namespace cbb_sc
